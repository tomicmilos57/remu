#ifndef GDBSTUB_h
#define GDBSTUB_h
#include "../CPU/cpu.h"
#include <cstdint>
#include <set>
#include <string>

class GdbStub {
public:
  GdbStub(CPU& cpu, int port);
  ~GdbStub();

  void poll();

private:
  CPU& cpu;
  int listen_fd = -1;
  int conn_fd = -1;

  bool halted = true;
  bool step_pending = false;

  static const uint32_t CTRL_C_MASK = 0xFFFF;
  uint32_t poll_counter = 0;

  std::set<uint32_t> breakpoints;

  bool recv_packet(std::string& out);
  void send_packet(const std::string& payload);
  void send_stop(int signal);
  bool ctrl_c_pending();
  void handle_packet(const std::string& packet);
  void detach();
};

#endif
