#include <cstdio>

#include "emulator.hpp"
#include "emulator_class.hpp"

#include <iostream>


int main(int argc, char **argv){
  if (argc != 2){
    cout<<"Losi parametri"<<endl;
    return 1;
  }
  string mem_file = argv[1];

  Emulator* emulator = new Emulator(mem_file);
  emulator->load_memory();

  emulator->execute();
  if (emulator->get_error()){
    cout<<"Emulated processor executed invalid instruction"<<endl;
  }
  else{
    emulator->write_regs();
  }
  delete emulator;
  return 0;
}