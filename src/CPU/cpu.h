#ifndef CPU_h
#define CPU_h
#include "../MEM/mem.h"
#include "csr.h"
#include <chrono>
#include <cstdint>
#include <string>
#include <fstream>
#include <vector>

class CPU {

public:
  CPU(MEM& memory);
  CPU(MEM& memory, uint32_t pc);
  ~CPU();

  int execute();
  bool handle_interrupt();
  void info_registers();
  void info_csr_registers();
  void info_pc();
  uint32_t get_pc();
  uint32_t get_instruction_number();
  void info_ir();
  void info_instruction_number();
  void info_unpriv_test(); // EXPECTS MEMORY ON ADDRESS 0x60000000
  void set_breakpoint(uint32_t breakpoint_begin, uint32_t breakpoint_end);

  void external_interrupt();

  uint32_t get_reg(int i) const       { return regfile[i]; }
  void     set_reg(int i, uint32_t v) { regfile[i] = v; regfile[0] = 0; }
  void     set_pc(uint32_t value)     { pc = value; }
  bool debug_read_byte (uint32_t vaddr, uint8_t& out);
  bool debug_write_byte(uint32_t vaddr, uint8_t value);
private:
  enum instruction {
    i_lui, i_auipc,
    i_jal, i_jalr,
    i_lb, i_lh, i_lw, i_lbu, i_lhu,
    i_addi, i_slti, i_sltiu, i_xori, i_ori, i_andi,
    i_slli, i_srli, i_srai,
    i_add, i_sub, i_sll, i_slt, i_sltu, i_xor, i_srl, i_sra, i_or, i_and,
    i_beq, i_bne, i_blt, i_bge, i_bltu, i_bgeu,
    i_sb, i_sh, i_sw,
    i_mul, i_mulh, i_mulhsu, i_mulhu, i_div, i_divu, i_rem, i_remu,
    i_fence, i_fence_i, i_sfence_vma, i_wfi,
    i_ecall, i_ebreak, i_mret, i_sret, i_uret,
    i_csrrw, i_csrrs,  i_csrrc,  i_csrrwi, i_csrrsi, i_csrrci,
    i_amoswap_w, i_amoadd_w, i_amoxor_w, i_amoand_w,
    i_amoor_w, i_amomin_w, i_amomax_w, i_amominu_w, i_amomaxu_w,
    i_invalid_instruction
  };
  struct Breakpoint{
    Breakpoint(uint32_t begin_breakpoint, uint32_t end_breakpoint){
      begin = begin_breakpoint;
      end = end_breakpoint;
    }
    uint32_t begin;
    uint32_t end;
  };

  MEM& memory;
  uint32_t pc = 0x00000000;
  uint32_t ir = 0;
  uint32_t instruction_number = 0;
  uint32_t mode = 3;
  uint32_t trap_cause = 0;
  uint32_t time_update_counter = 0;
  bool time_started = false;
  std::chrono::steady_clock::time_point time_epoch =
      std::chrono::steady_clock::now();

  std::ofstream ofile;

  uint32_t regfile[32] = {};

  CSR csr;

  std::vector<Breakpoint*> breakpoints;

  instruction decode_instruction();
  int execute_instruction(instruction inst);
  void handle_s_interrupt();
  void handle_m_interrupt();
  void tick_time();
  void check_timer_interrupt();
  uint32_t resolve_address(uint32_t vaddr);
  uint8_t* debug_host_ptr(uint32_t paddr);
  bool debug_translate(uint32_t vaddr, uint32_t& paddr);

  static const uint32_t TLB_SIZE = 256;
  static const uint32_t TLB_INVALID_TAG = 0xFFFFFFFF;

  uint32_t tlb_tag[TLB_SIZE];
  uint32_t tlb_ppn[TLB_SIZE];
  uint8_t* tlb_host[TLB_SIZE];

  void tlb_flush(){
    for (uint32_t i = 0; i < TLB_SIZE; i++) {
      tlb_tag[i]  = TLB_INVALID_TAG;
      tlb_host[i] = nullptr;
    }
  }
  void csr_write(uint32_t sel, uint32_t value){
    csr.set(sel, value);
    if (sel == 0x180) tlb_flush();
  }

  uint8_t* host_ptr(uint32_t vaddr);
  uint32_t read32(uint32_t vaddr);
  uint16_t read16(uint32_t vaddr);
  uint8_t  read8 (uint32_t vaddr);
  void write32(uint32_t vaddr, uint32_t value);
  void write16(uint32_t vaddr, uint16_t value);
  void write8 (uint32_t vaddr, uint8_t  value);

  uint32_t read32_pa(uint32_t paddr){ return memory.fetch_word(paddr); }
  void write32_pa(uint32_t paddr, uint32_t value){ memory.store_word(paddr, value); }
};


#endif
