#ifndef LINKER_FILE_HPP
#define LINKER_FILE_HPP

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../assembler/elf_structures.hpp"

using namespace std;

class LinkerFile {

  friend class Linker;

  bool valid = false;

  vector<ElfSectionHeader> sections;
  vector<ElfSymbol> symbols;
  vector<ElfRelocation> relocations;
  vector<vector<uint8_t>> section_data;
  ElfHeader *header;

public:
  LinkerFile(FILE * file);
  ~LinkerFile();

  bool read(FILE * file);
  bool read(string & path);
  bool is_valid();

  void print();

};

#endif