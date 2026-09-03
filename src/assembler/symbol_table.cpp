#include "../../inc/assembler/symbol_table.hpp"
#include <iostream>

using namespace std;

static const char* symbol_type_to_string(SymbolType type) {
  switch (type) {
    case NOTYPE: return "NOTYPE";
    case SCTN: return "SCTN";
    case OBJECT: return "OBJECT";
    default: return "UNKNOWN";
  }
}

static const char* bind_type_to_string(BindType bind) {
  switch (bind) {
    case UNDEFINED: return "UNDEFINED";
    case LOCAL: return "LOCAL";
    case GLOB: return "GLOB";
    default: return "UNKNOWN";
  }
}

SymbolTableEntry* SymbolTable::exist_name(string name){
  for (SymbolTableEntry* entry: entries){
    if (entry->name == name) return entry;
  }
  return nullptr;
}

int SymbolTable::insert_entry(string name, uint32_t index, uint32_t size, uint32_t value, SymbolType type, BindType bind, bool section){
  if (section){
    index = globalID;
  }
  
  SymbolTableEntry* existing = exist_name(name);
  if (existing){
    if (existing->index == 0){
      existing->index = index;
      existing->size = size;
      existing->type = type;
      existing->value = value;
      return 0;
    }
    return 1;
  }
  SymbolTableEntry* new_entry = new SymbolTableEntry(value, size, type, bind, index, name, globalID++);
  entries.push_back(new_entry);

  return 0;
}

int SymbolTable::update_entry(){
  return 0;
}

void SymbolTable::print(FILE * f){
  fprintf(f, "%-6s | %-12s | %-8s | %-8s | %-12s | %-12s | %-24s\n",
          "ID", "VALUE", "SIZE", "INDEX", "TYPE", "BIND", "NAME");
  fprintf(f, "-------|--------------|----------|----------|--------------|--------------|--------------------------\n");

  for (SymbolTableEntry* entry: entries) {
    // if (!entry || entry->name.empty()) continue;
    fprintf(f, "%-6u | 0x%-10X | %-8u | %-8u | %-12s | %-12s | %-24s\n",
            entry->ID,
            entry->value,
            entry->size,
            entry->index,
            symbol_type_to_string(entry->type),
            bind_type_to_string(entry->bind),
            entry->name.c_str());
  }
}

SymbolTableEntry* SymbolTable::find(uint32_t id){
  for (SymbolTableEntry* entry: entries){
    if (entry->ID == id) return entry;
  }
  return nullptr;
}