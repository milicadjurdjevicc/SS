#include "emulator_class.hpp"
#include "hex_map.hpp"

#include <fcntl.h>
#include <unistd.h>

void Emulator::reset_terminal(){
  if (terminal_configured){
    return;
  }

  terminal_is_tty = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &old_terminal) == 0;
  if (terminal_is_tty){
    termios raw_terminal = old_terminal;
    cfmakeraw(&raw_terminal);
    raw_terminal.c_cc[VMIN] = 0;
    raw_terminal.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw_terminal) != 0){
      terminal_is_tty = false;
    }
  }

  old_terminal_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
  if (old_terminal_flags != -1){
    fcntl(STDIN_FILENO, F_SETFL, old_terminal_flags | O_NONBLOCK);
  }
  terminal_configured = old_terminal_flags != -1;
}

void Emulator::stop_terminal(){
  if (!terminal_configured){
    return;
  }

  if (terminal_is_tty){
    tcsetattr(STDIN_FILENO, TCSANOW, &old_terminal);
  }
  if (old_terminal_flags != -1){
    fcntl(STDIN_FILENO, F_SETFL, old_terminal_flags);
  }
  terminal_configured = false;
  terminal_is_tty = false;
}

void Emulator::check_terminal(){
  if (!terminal_configured || csr[handler] == 0 || (csr[status] & 0x2) || terminal_interrupt){
    return;
  }

  unsigned char input;
  if (::read(STDIN_FILENO, &input, sizeof(input)) == sizeof(input)){
    write_byte(terminal_in, input);
    terminal_interrupt = true;
  }
}



void Emulator::load_memory(){
  mem_file = "output/" + mem_file;
  FILE* f = fopen(mem_file.c_str(), "rb");
  if (!f) {
    return;
  }

  while (!feof(f)) {
    HexMap entry;
    if (fread(&entry, sizeof(entry), 1, f) != 1) {
      break;
    }

    for (uint8_t i = 0; i < entry.byte_count; ++i) {
      write_byte(entry.start_address + i, entry.byte[i]);
    }
  }

  fclose(f);
}

void Emulator::write(uint32_t addr, uint32_t data){

  if (addr >= terminal_out && addr <= terminal_out + 3){
    cout << static_cast<char>(data & 0xFF) << flush;
    return;
  }

  write_byte(addr + 3, (data >> 24) & 0xFF);
  write_byte(addr + 2, (data >> 16) & 0xFF);
  write_byte(addr + 1, (data >> 8) & 0xFF);
  write_byte(addr, data & 0xFF);
}

uint32_t Emulator::read(uint32_t addr){
  if (addr >= terminal_in && addr <= terminal_in + 3){
    terminal_interrupt = false;
    return read_byte(terminal_in);
  }
  uint32_t data = 0;
  data |= (read_byte(addr + 3) << 24);
  data |= (read_byte(addr + 2) << 16);
  data |= (read_byte(addr + 1) << 8);
  data |= read_byte(addr);
  return data;
}

void Emulator::write_byte(uint32_t addr, uint8_t data){
  uint32_t page = addr >> 16;
  uint32_t offset = addr & 0xFFFF;
  if (memory[page] == nullptr){
    memory[page] = new uint8_t[0x10000];
    for (int i = 0; i < 0x10000; i++){
      memory[page][i] = 0;
    }
  }
  memory[page][offset] = data;
}

void Emulator::interrupt(){
  registers[sp] -= 4;
  write(registers[sp], csr[status]);
  registers[sp] -= 4;
  write(registers[sp], registers[pc]);
  //maskiranje prekida
  csr[status] |= 0x4;
  registers[pc] = csr[handler];
}

uint32_t Emulator::read_byte(uint32_t addr){
  uint32_t page = addr >> 16;
  uint32_t offset = addr & 0xFFFF;
  if (memory[page] == nullptr){
    memory[page] = new uint8_t[0x10000];
    for (int i = 0; i < 0x10000; i++){
      memory[page][i] = 0;
    }
  }
  return memory[page][offset];
}

void Emulator::execute(){

  reset_terminal();

  while (true){

    uint32_t instruction = read(registers[pc]);
    // cout<<"PC: "<<hex<<registers[pc]<<" Instruction: "<<hex<<instruction<<endl;
    registers[pc] += 4;

    uint8_t oc = (instruction & 0xF0000000) >> 28;
    uint8_t mod = (instruction & 0x0F000000) >>24;
    uint8_t a = (instruction & 0x00F00000) >> 20;
    uint8_t b = (instruction & 0x000F0000) >> 16;
    uint8_t c = (instruction & 0x0000F000) >> 12;
    uint32_t displacement = (instruction & 0xFFF);
    if (displacement & 0x800) displacement |= 0xFFFFF000;

    // cout<<"oc: "<<hex<<(int)oc<<" mod: "<<hex<<(int)mod<<" a: "<<hex<<(int)a<<" b: "<<hex<<(int)b<<" c: "<<hex<<(int)c<<" displacement: "<<hex<<(int)displacement<<endl;
    switch(oc){
      case 0x0:{
        // cout<<"halt"<<endl;
        if (instruction == 0){
          stop_terminal();
          return;
        }
        else{
          csr[cause] = 1;
          error = true;
        }
        break;
      }
      case 0x1:{
        // cout<<"int"<<endl;
        //stavlja 4 u cause registar
        if (instruction != 0x10000000){
          csr[cause] = 1;
          error = true;
          break;
        }
        //push status
        registers[sp] -= 4;
        write(registers[sp], csr[status]);
        //push pc
        registers[sp] -= 4;
        write(registers[sp], registers[pc]);
        //cause = 4
        csr[cause] = 4;
        //status = status | 4
        csr[status] |= 0x4;
        //pc = handler
        registers[pc] = csr[handler];
        break;
      }
      case 0x2:{
        // cout<<"call"<<endl;
        switch(mod){
          case 0x0:{
            registers[sp] -= 4;
            write(registers[sp], registers[pc]);
            registers[pc] = registers[a] + registers[b] + displacement;
            break;
          }
          case 0x1:{
            //push pc
            registers[sp] -= 4;
            write(registers[sp], registers[pc]);
            registers[pc] = read(registers[a] + registers[b] + displacement);
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x3:{
        switch(mod){
          case 0x0:{
            // cout<<"jmp"<<endl;
            registers[pc] = registers[a] + displacement;
            break;
          }
          case 0x1:{
            // cout<<"beq"<<endl;
            if (registers[c] == registers[b]){
              registers[pc] = registers[a] + displacement;
            }
            break;
          }
          case 0x2:{
            // cout<<"bne"<<endl;
            if (registers[c] != registers[b]){
              registers[pc] = registers[a] + displacement;
            }
            break;
          }
          case 0x3:{
            // cout<<"bgt"<<endl;
            if ((int)registers[b] > (int)registers[c]){
              registers[pc] = registers[a] + displacement;
            }
            break;
          }
          case 0x8:{
            // cout<<"jmp mem"<<endl;
            registers[pc] = read(registers[a] + displacement);
            break;
          }
          case 0x9:{
            // cout<<"beq mem"<<endl;
            if (registers[c] == registers[b]){
              registers[pc] = read(registers[a] + displacement);
            }
            break;
          }
          case 0xA:{
            // cout<<"bne mem"<<endl;
            if (registers[c] != registers[b]){
              registers[pc] = read(registers[a] + displacement);
            }
            break;
          }
          case 0xB:{
            // cout<<"bgt mem"<<endl;
            if ((int)registers[b] > (int)registers[c]){
              registers[pc] = read(registers[a] + displacement);
            }
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x4:{
        // cout<<"xchg"<<endl;
        uint32_t temp = registers[b]; 
        registers[b] = registers[c];
        registers[c] = temp;
        break;
      }
      case 0x5:{
        // cout<<"arithmetic ";
        switch(mod){
          case 0x0:{
            // cout<<"add"<<endl;
            registers[a] = registers[b] + registers[c];
            break;
          }
          case 0x1:{
            // cout<<"sub"<<endl;
            registers[a] = registers[b] - registers[c];
            break;
          }
          case 0x2:{
            // cout<<"mul"<<endl;
            registers[a] = registers[b] * registers[c];
            break;
          }
          case 0x3:{
            // cout<<"div"<<endl;
            if (registers[c] == 0){
              error = true;
              csr[cause] = 1;
              break;
            }
            registers[a] = registers[b] / registers[c];
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x6:{
        // cout<<"logic ";
        switch(mod){
          case 0x0:{
            // cout<<"not"<<endl;
            registers[a] = ~registers[b];
            break;
          }
          case 0x1:{
            // cout<<"and"<<endl;
            registers[a] = registers[b] & registers[c];
            break;
          }
          case 0x2:{
            // cout<<"or"<<endl;
            registers[a] = registers[b] | registers[c];
            break;
          }
          case 0x3:{
            // cout<<"xor"<<endl;
            registers[a] = registers[b] ^ registers[c];
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x7:{
        // cout<<"shift ";
        switch(mod){
          case 0x0:{
            // cout<<"shl"<<endl;
            registers[a] = registers[b] << registers[c];
            break;
          }
          case 0x1:{
            // cout<<"shr"<<endl;
            registers[a] = registers[b] >> registers[c];
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x8:{
        // cout<<"st"<<endl;
        switch(mod){
          case 0x0:{
            // cout<<"st reg"<<endl;
            write(registers[a] + registers[b] + displacement, registers[c]);
            break;
          }
          case 0x1:{
            registers[a] = registers[a] + displacement;
            write(registers[a], registers[c]);
            break;
          }
          case 0x2:{
            // cout<<"st mem"<<endl;
            write(read(registers[a] + registers[b] + displacement), registers[c]);
            break;
          }
          default:{
            error = true;
            csr[cause] = 1;
            break;
          }
        }
        break;
      }
      case 0x9:{
        //proveri sada drugi deo najviseg bajta, da vidis tacno koja je instrukcija
        switch(mod){
          case 0x0:{
            // cout<<"csrrd"<<endl;
            if (a == 0) break;
            registers[a] = csr[b];
            break;
          }
          case 0x1:{
            if (a == 0) break;
            // cout<<"ld reg"<<endl;
            registers[a] = registers[b] + displacement;
            break;
          }
          case 0x2:{
            // cout<<"ld mem"<<endl;
            if (a == 0) break;
            registers[a] = read(registers[b] + registers[c] + displacement);
            break;
          }
          case 0x3:{
            // cout<<"pop/ret"<<endl;
            registers[a] = read(registers[b]);
            registers[b] += displacement;
            break;
          }
          case 0x4:{
            // cout<<"csrwr"<<endl;
            csr[a] = registers[b];
            break;
          }
          case 0x5:{
            csr[a] = csr[b] | displacement;
            break;
          }
          case 0x6:{
            csr[a] = read(registers[b] + registers[c] + displacement);
            break;
          }
          case 0x7:{
            // cout<<"iret"<<endl;
            registers[a] = read(registers[b]);
            registers[b] += displacement;
            break;
          }
          default:{
            csr[cause] = 1;
            error = true;
            break;
          }
        }
        break;
      }
      default:{
        error = true;
        csr[cause] = 1;
        break;
      }
    }

    registers[0] = 0;

    check_terminal();

    //proveri status i da li treba da se ode u prekidnu rutinu
    if (csr[cause] == 1){
      //losa instrukcija
      error = true;
      cout<<"Emulated processor executed illegal instruction"<<endl;
      stop_terminal();
      return;
    }
    if (!(csr[status] & 0x4) && !(csr[status] & 0x1) && timer_interrupt){
      //prekid tajmera
      cout<<"Timer interrupt"<<endl;
      csr[cause] = 2;
      interrupt();
    }

    if (!(csr[status] & 0x4) && !(csr[status] & 0x2) && terminal_interrupt){
      //prekid terminala
      // cout<<"Terminal interrupt"<<endl;
      csr[cause] = 3;
      interrupt();
    }
  }

  stop_terminal();

}

void Emulator::write_regs(){
  cout<<"Emulated processdor executed halt instruction"<<endl;
  cout<<"Emulated processor state"<<endl;
  for (int i = 0; i < 16; i += 4){
    printf("r%-2d: 0x%08X r%-2d: 0x%08X r%-2d: 0x%08X r%-2d: 0x%08X\n", i, registers[i], i+1, registers[i+1], i+2, registers[i+2], i+3, registers[i+3]);
  }
  printf("status: 0x%08X handler: 0x%08X cause: 0x%08X\n", csr[0], csr[1], csr[2]);
}