#ifndef EMULATOR_CLASS_HPP
#define EMULATOR_CLASS_HPP

#include <vector>
#include <cstdint>
#include <iostream>
#include <string>
#include <termios.h>

using namespace std;

class Emulator{

  vector<uint8_t*> memory; 
  //0 - 0, 15 - pc, 14 - sp
  uint32_t registers[16];
  //0 - status,  1  - handler,  2 - cause
  uint32_t csr[3];

  int pc = 15, sp = 14;
  int status = 0, handler = 1, cause = 2;
  string mem_file;

  uint32_t terminal_out = 0xFFFFFF00;
  uint32_t terminal_in = 0xFFFFFF04;
  termios old_terminal{};
  int old_terminal_flags = -1;
  bool terminal_configured = false;
  bool terminal_is_tty = false;

  void interrupt();

  //memory
  void write(uint32_t addr, uint32_t data);
  uint32_t read(uint32_t addr);
  uint32_t read_byte(uint32_t addr);
  void write_byte(uint32_t addr, uint8_t data);

  //terminal
  void reset_terminal();
  void stop_terminal();
  void check_terminal();

  bool error = false, timer_interrupt = false, terminal_interrupt = false;


public:
  Emulator(string mf){
    mem_file = mf;
    for (int i = 0; i< 0x10000; i++){
      memory.push_back(nullptr);
    }
    for (int i = 0; i< 16; i++){
      registers[i] = 0;
    }
    for (int i = 0; i< 3; i++){
      csr[i] = 0;
    }
    registers[pc] = 0x40000000;
  }

  bool get_error(){ return error; }

  void execute();

  void load_memory();
  void write_regs();
};

#endif