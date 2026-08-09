#include "gdbstub.h"
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

static void put_byte(std::string& out, uint8_t byte) {
  char HEX[] = "0123456789abcdef";
  out += HEX[(byte >> 4) & 0xF];
  out += HEX[byte & 0xF];
}

static void put_word(std::string& out, uint32_t value) {
  for (int i = 0; i < 4; i++)
    put_byte(out, (value >> (8 * i)) & 0xFF);
}

static int hex_digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static uint32_t take_hex(const char*& p) {
  uint32_t value = 0;
  int digit;
  while ((digit = hex_digit(*p)) >= 0) {
    value = (value << 4) | (uint32_t)digit;
    p++;
  }
  return value;
}

static uint32_t take_word(const char*& p) {
  uint32_t value = 0;
  for (int i = 0; i < 4; i++) {
    int hi = hex_digit(*p++);
    int lo = hex_digit(*p++);
    if (hi < 0 || lo < 0) return value;
    value |= (uint32_t)((hi << 4) | lo) << (8 * i);
  }
  return value;
}

GdbStub::GdbStub(CPU& cpu, int port) : cpu(cpu) {
  listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    exit(3);
  }
  int one = 1;
  setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(port);

  if (bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
    exit(4);
  }
  if (listen(listen_fd, 1) < 0) {
    exit(5);
  }

  conn_fd = accept(listen_fd, nullptr, nullptr);
  if (conn_fd < 0) {
    exit(6);
  }

  setsockopt(conn_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
  std::cout << "GDB connected." << std::endl;
}


GdbStub::~GdbStub() {
  if (conn_fd >= 0)
    close(conn_fd);
  if (listen_fd >= 0)
    close(listen_fd);
}

void GdbStub::detach() {
  if (conn_fd >= 0) close(conn_fd);
  conn_fd = -1;
  halted = false;
  step_pending = false;
  breakpoints.clear();
}

void GdbStub::send_stop(int signal) {
  std::string reply = "S";
  put_byte(reply, (uint8_t)signal);
  send_packet(reply);
}

void GdbStub::poll() {

  if (step_pending) {
    step_pending = false;
    halted = true;
    send_stop(5);
  } else if (!breakpoints.empty() && breakpoints.count(cpu.get_pc())) {
    halted = true;
    send_stop(5);
  }

  while (halted && conn_fd >= 0) {
    std::string packet;
    if (!recv_packet(packet)) {
      detach();
      return;
    }
    handle_packet(packet);
  }
}

bool GdbStub::recv_packet(std::string& out) {
  char c;

  while (true){
    recv(conn_fd, &c, 1, 0);
    if(c == '$') break;
  }

  while (true) {
    recv(conn_fd, &c, 1, 0);
    if(c == '#') break;
    out += c;
  }

  char discard;
  recv(conn_fd, &discard, 1, 0);
  recv(conn_fd, &discard, 1, 0);

  char ack = '+';
  if (send(conn_fd, &ack, 1, 0) != 1) return false;

  return true;
}

void GdbStub::handle_packet(const std::string& packet) {
  //std::cout << packet << std::endl;
  if (packet.empty()) {
    send_packet("");
    return;
  }

  const char* p = packet.c_str();

  switch (packet[0]) {

  case 'q':
    if (packet.compare(0, 11, "qSupported:") == 0 || packet == "qSupported")
      send_packet("PacketSize=4000;swbreak+");
    else if (packet == "qAttached")
      send_packet("1");
    else
      send_packet("");
    return;

  case 'H':
    send_packet("OK");
    return;

  case '?':
    send_stop(5);
    return;

  case 'g': {
    std::string reply;
    for (int i = 0; i < 32; i++) put_word(reply, cpu.get_reg(i));
    put_word(reply, cpu.get_pc());
    send_packet(reply);
    return;
  }

  case 'G': {
    p++;
    for (int i = 0; i < 32; i++) cpu.set_reg(i, take_word(p));
    cpu.set_pc(take_word(p));
    send_packet("OK");
    return;
  }

  case 'p': {
    p++;
    uint32_t n = take_hex(p);

    std::string reply;
    uint32_t word;

    if(n >= 32)
      word = cpu.get_pc();
    else
      word = cpu.get_reg(n);

    put_word(reply, word);
    send_packet(reply);
    return;
  }

  case 'P': {
    p++;
    uint32_t n = take_hex(p);
    p++;
    uint32_t value = take_word(p);
    if (n >= 32) cpu.set_pc(value);
    else cpu.set_reg(n, value);
    send_packet("OK");
    return;
  }

  case 'm': {
    p++;
    uint32_t addr = take_hex(p);
    p++;
    uint32_t len = take_hex(p);

    std::string reply;
    for (uint32_t i = 0; i < len; i++) {
      uint8_t byte;
      if (!cpu.debug_read_byte(addr + i, byte)) {
        send_packet("E14");
        return;
      }
      put_byte(reply, byte);
    }
    send_packet(reply);
    return;
  }

  case 'Z':
  case 'z': {
    if (packet.size() < 4 || packet[1] != '0' || packet[2] != ',') {
      send_packet("");
      return;
    }
    p += 3;
    uint32_t addr = take_hex(p);

    if (packet[0] == 'Z') breakpoints.insert(addr);
    else breakpoints.erase(addr);

    send_packet("OK");
    return;
  }

  case 'c':
    halted = false;
    return;

  case 's':
    halted = false;
    step_pending = true;
    return;

  case 'D':
    send_packet("OK");
    detach();
    return;

  case 'k':
    detach();
    exit(0);

  default:
    send_packet("");
    return;
  }
}

void GdbStub::send_packet(const std::string& payload) {
  if (conn_fd < 0) return;

  uint8_t checksum = 0;
  for (char c : payload) checksum += (uint8_t)c;

  std::string frame = "$" + payload + "#";
  char HEX[] = "0123456789abcdef";
  frame += HEX[(checksum >> 4) & 0xF];
  frame += HEX[checksum & 0xF];

  for (int attempt = 0; attempt < 5; attempt++) {
    if (send(conn_fd, frame.data(), frame.size(), 0) != (ssize_t)frame.size())
      return;

    char ack;
    if (recv(conn_fd, &ack, 1, 0) != 1) return;
    if (ack != '-') return;
  }
}
