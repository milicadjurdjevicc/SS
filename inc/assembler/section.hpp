#ifndef SECTION_HPP
#define SECTION_HPP

#include <cstdint> 
#include <string>
#include <vector>

using namespace std;

enum RelocationType {LOC_RELOC, GLOB_RELOC};

class RelocationEntry{

  uint32_t offset;
  RelocationType type;
  string symbol_name;
  uint32_t symbol_ID;
  uint32_t addend;

  friend class Section;
  friend class Assembler;
  friend class Linker;

public:

  RelocationEntry(uint32_t o, RelocationType t, string s, uint32_t a, uint32_t id){
    offset = o;
    type = t;
    symbol_name = s;
    symbol_ID = id;
    addend = a;
  }

};

class LiteralPoolEntry{

  friend class Section;

  uint32_t literal;
  string symbol = "";

  vector<uint32_t> addresses;

public:

  LiteralPoolEntry(uint32_t l, string s, uint32_t a){
    symbol = s;
    literal = l;
    addresses.push_back(a);
  }

};

class Section{

  vector <RelocationEntry*> relocatoin_entries;
  vector <LiteralPoolEntry*> pool_entries;
  vector <uint8_t> code;

  string name;
  uint32_t index;
  uint32_t pool_size = 0;
  uint32_t section_num = 0;

  uint32_t location_counter = 0;
  uint32_t last_pool_entry = 0;
  uint32_t start_address = 0;
  uint32_t relocation_fixup = 0;

  bool set_start_address = false;

  friend class Assembler;
  friend class Linker;

public:


  Section(string n, uint32_t i, uint32_t num, uint32_t start = 0){
    name = n;
    index = i;
    section_num = num; 
    start_address = start;
    location_counter = 0;
  }

  void insert_relocation_entry(RelocationType type, string symbol, uint32_t addend, uint32_t id, uint32_t offset);
  void insert_pool_entry(uint32_t addr, uint32_t literal = 0, string symbol = "");
  void insert_code(int length, const uint8_t* bytes, bool del = true);
  void insert_code_linker(int length, vector<uint8_t> bytes);
  void fixup_pool();
  bool pool_needed(int lc); 

  void print(FILE * f);

};

#endif