#ifndef SYMBOL_TABLE_HPP
#define SYMBOL_TABLE_HPP


#include <cstdint>
#include <string>
#include <vector>

using namespace std;

enum SymbolType {NOTYPE, SCTN, OBJECT}; 
enum BindType {UNDEFINED, LOCAL, GLOB};

class SymbolTableEntry{
  uint32_t ID;
  uint32_t value;
  uint32_t size;
  SymbolType type;
  BindType bind;
  uint32_t index;
  string name;

  friend class SymbolTable;
  friend class Assembler;
  friend class Linker;  
  friend class Section;

public:
  SymbolTableEntry(){}

  SymbolTableEntry(uint32_t v, uint32_t s, SymbolType t, BindType b, uint32_t i, string n, uint32_t id){
    ID = id;
    value = v;
    size = s;
    type = t;
    bind = b;
    index = i;
    name = n;
  }
};


class SymbolTable{

  friend class Assembler;
  friend class Linker;

  uint32_t globalID = 1;
  uint32_t ABS = 0xFFFFFFFF;
  vector<SymbolTableEntry*> entries;

public:

  int insert_entry(string name, uint32_t index, uint32_t size, uint32_t value, SymbolType type, BindType bind, bool section = false);

  int update_entry();


  SymbolTableEntry* exist_name(string name);
  SymbolTableEntry* find(uint32_t id);

  //TODO dodaj parametre i implementiraj
  SymbolTable(){
    SymbolTableEntry* nullEntry = new SymbolTableEntry(0, 0, NOTYPE, UNDEFINED, 0, "", 0);
    entries.push_back(nullEntry);
  }  

  void print(FILE* f = stdout);

};

#endif