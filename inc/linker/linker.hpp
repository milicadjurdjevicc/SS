#ifndef LINKER_HPP
#define LINKER_HPP

#include <string>
using namespace std;

enum LinkerMode {
  LINKER_MODE_ERROR = 0,
  LINKER_MODE_HEX = 1,
  LINKER_MODE_RELOC = 2
};

class SectionPlace {

  friend class Linker;
  
  string name;
  uint32_t address;

public:

  SectionPlace(string n, uint32_t a) {
    name = n;
    address = a;
  }
};

int main(int argc, char** argv);

#endif