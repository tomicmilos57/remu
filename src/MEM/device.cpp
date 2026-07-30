#include "device.h"
#include <iostream>

RAM::RAM(int size, std::string filename){

  //Allocate RAM memory
  this->memory = new uint8_t[size]();
  this->size = size;

  //Open bin file
  std::ifstream file(filename, std::ios::binary);
  if (!file) throw std::runtime_error("Cannot open file.");

  //Get size of bin file
  file.seekg(0, std::ios::end);
  std::streamsize filesize = file.tellg();
  file.seekg(0, std::ios::beg);

  if (filesize > size) throw std::runtime_error("File does not fit in RAM.");

  //Read bin file inside memory
  if (!file.read(reinterpret_cast<char*>(memory), filesize)) throw std::runtime_error("Error reading file.");

}

RAM::RAM(int size){

  //Allocate RAM memory
  this->memory = new uint8_t[size]();
  this->size = size;
}

GPU::GPU(){
  int size = 16 * 1024;

  //Allocate GPU memory
  this->memory = new uint8_t[size]();
  this->size = size;
}

GPU::GPU(std::string filename){
  int size = 16 * 1024;

  //Allocate GPU memory
  this->memory = new uint8_t[size]();
  this->size = size;

  //Open bin file
  std::ifstream file(filename, std::ios::binary);
  if (!file) throw std::runtime_error("Cannot open file.");

  //Get size of bin file
  file.seekg(0, std::ios::end);
  std::streamsize filesize = file.tellg();
  file.seekg(0, std::ios::beg);

  if (filesize > size) throw std::runtime_error("File does not fit in GPU memory.");

  //Read bin file inside memory
  if (!file.read(reinterpret_cast<char*>(memory), filesize)) throw std::runtime_error("Error reading file.");

}

EXIT::EXIT(){
  this->memory = new uint8_t[4]();
  this->size = 4;
}

bool EXIT::should_exit(){
    uint32_t value =
        memory[0] |
        (memory[1] << 8) |
        (memory[2] << 16) |
        (memory[3] << 24);

    return value == 0x5555;
}

void EXIT::store_byte(uint32_t address, uint8_t byte){
  memory[address] = byte;
  if (should_exit())
    exit(0);
}

void EXIT::store_half(uint32_t address, uint16_t half){
  memory[address] = half & 0xFF;
  memory[address + 1] = (half >> 8) & 0xFF;
  if (should_exit())
    exit(0);
}

void EXIT::store_word(uint32_t address, uint32_t word){
  memory[address] = word & 0xFF;
  memory[address + 1] = (word >> 8) & 0xFF;
  memory[address + 2] = (word >> 16) & 0xFF;
  memory[address + 3] = (word >> 24) & 0xFF;
  if (should_exit())
    exit(0);
}

int Device::get_size(){
  return size;
}

Device::~Device(){
  delete[] memory;
}

uint8_t Device::fetch_byte(uint32_t address){
  return memory[address];
}

uint16_t Device::fetch_half(uint32_t address){
  return (memory[address] | (memory[address + 1] << 8));
}

uint32_t Device::fetch_word(uint32_t address){
  return (memory[address] |
      (memory[address + 1] << 8) |
      (memory[address + 2] << 16) |
      (memory[address + 3] << 24));
}


void Device::store_byte(uint32_t address, uint8_t byte){
  memory[address] = byte;
}

void Device::store_half(uint32_t address, uint16_t half){
  memory[address] = half & 0xFF;
  memory[address + 1] = (half >> 8) & 0xFF;
}

void Device::store_word(uint32_t address, uint32_t word){
  memory[address] = word & 0xFF;
  memory[address + 1] = (word >> 8) & 0xFF;
  memory[address + 2] = (word >> 16) & 0xFF;
  memory[address + 3] = (word >> 24) & 0xFF;
}
