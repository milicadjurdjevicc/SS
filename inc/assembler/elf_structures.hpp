#ifndef ELF_STRUCTURES_HPP
#define ELF_STRUCTURES_HPP

#include "assembler_class.hpp"
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <cstring>
#include <cstdint>


struct ElfHeader {
  char magic[4];             
  uint16_t version;
  uint16_t section_count;
  uint32_t section_headers_offset;
  uint32_t symbol_table_offset;
  uint32_t symbol_count;
};

struct ElfSectionHeader {
  char name[32];
  uint32_t index;
  uint32_t data_offset;
  uint32_t data_size;
  uint32_t relocation_offset;
  uint32_t relocation_count;
  uint32_t section_num;
  uint32_t relocation_fixup;
};

struct ElfSymbol {
  char name[32];
  uint32_t id;
  uint32_t value;
  uint32_t size;
  uint32_t section_index;
  uint32_t type;
  uint32_t bind;
};

struct ElfRelocation {
  uint32_t section_index;
  uint32_t offset;
  uint32_t type;
  uint32_t symbol_id;
  int32_t addend;
};

#endif


