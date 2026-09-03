#include "../../inc/assembler/section.hpp"

#include <iostream>

static const char* relocation_type_to_string_for_debug(RelocationType type) {
  switch (type) {
    case LOC_RELOC: return "LOC_RELOC";
    case GLOB_RELOC: return "GLOB_RELOC";
    default: return "UNKNOWN";
  }
}

void Section::insert_relocation_entry(RelocationType type, string symbol, uint32_t addend, uint32_t id, uint32_t offset){

  RelocationEntry * new_entry = new RelocationEntry(offset, type, symbol, addend, id);
  relocatoin_entries.push_back(new_entry);
}

void Section::insert_pool_entry(uint32_t addr, uint32_t literal, string symbol){
  //prvo proveri da li taj literal/simbol vec postoji u listi
  // std::cout<<"Ubacujem pool entry " << symbol << literal << " za adresu " << addr <<std::endl;
  for (LiteralPoolEntry* entry: pool_entries){
    //ako postoji dodaj adresu u njegov vektor
    if ((symbol != "" && symbol == entry->symbol) || (symbol == "" && literal == entry->literal)){
      entry->addresses.push_back(addr);
      return;
    }
  }

  // cout<<"Dodajem novi pool entry literal: "<<literal<<" symbol: "<<symbol<<" za adresu: "<<addr<<endl;
  
  //ako ne napravi novi
  LiteralPoolEntry * new_entry = new LiteralPoolEntry(literal, symbol, addr);
  pool_entries.push_back(new_entry);
  last_pool_entry = addr;

  pool_size += 4;
}

void Section::insert_code(int length, const uint8_t* bytes, bool del){
  // std::cout<<"\tPC: " << location_counter << std::endl; 
  if (pool_needed(location_counter + length)) fixup_pool();
  for (int i = 0; i< length; i++){
    code.push_back(bytes[i]);
  }
  location_counter += length;
  if (del) delete [] bytes;
}

void Section::insert_code_linker(int length, vector<uint8_t> bytes){
  for (int i = 0; i< length; i++){
    code.push_back(bytes[i]);
  }
  location_counter += length;
}

bool Section::pool_needed(int lc){
  uint32_t difference = lc - last_pool_entry + 8;
  return (last_pool_entry>0 && pool_entries.size()>0) && (difference >= (1<<12));
}

void Section::fixup_pool(){
  last_pool_entry = 0;
  //doda se skok za onoliko koliko ce da zauzme pool pc <= pc + pool_size
  //0b1001 0b0001 | 0xF 0xF | 0x00 | 0x00 -> mora da ide u literal skok zbog emuliranja, a na nultom pomeraju je
  insert_code(4, new uint8_t[4]{0x91, 0xFF, 0, 0});
  insert_code(4, new uint8_t[4]{
              (uint8_t)(pool_size & 0xFF), 
              (uint8_t)((pool_size >> 8) & 0xFF),
              (uint8_t)((pool_size >> 16) & 0xFF), 
              (uint8_t)((pool_size >> 24) & 0xFF)
              });

  for (LiteralPoolEntry* entry: pool_entries){
    for (uint32_t addr: entry->addresses){
      //jer jos nije upisano???
      uint32_t diff = location_counter - addr-4;
      code[addr] = diff & 0xFF;
      code[addr+1] |= (diff >> 8);
    }
    if (entry->symbol != ""){
      //treba da se napravi relokacioni zapis
      insert_relocation_entry(GLOB_RELOC, entry->symbol, 0, 0, location_counter);
    }
    insert_code(4, new uint8_t[4]{
                (uint8_t)(entry->literal & 0xFF), 
                (uint8_t)((entry->literal >> 8) & 0xFF),
                (uint8_t)((entry->literal >> 16) & 0xFF), 
                (uint8_t)((entry->literal >> 24) & 0xFF)
                });
   
  }

  pool_entries.clear();
  
}

void Section::print(FILE * f){
  fprintf(f, "=== SECTION: %s ===\n", name.c_str());
  fprintf(f, "%-20s: %u\n", "index", index);
  fprintf(f, "%-20s: %u\n", "section_num", section_num);
  fprintf(f, "%-20s: %u\n", "location_counter", location_counter);
  fprintf(f, "%-20s: 0x%08X\n", "start_address", start_address);
  fprintf(f, "%-20s: %u\n", "pool_size", pool_size);
  fprintf(f, "%-20s: %u\n", "last_pool_entry", last_pool_entry);
  fprintf(f, "%-20s: %u\n", "relocation_fixup", relocation_fixup);
  fprintf(f, "%-20s: %s\n", "set_start_address", set_start_address ? "true" : "false");
  fprintf(f, "%-20s: %zu\n", "code_size", code.size());
  fprintf(f, "%-20s: %zu\n", "relocation_entries", relocatoin_entries.size());
  fprintf(f, "%-20s: %zu\n", "pool_entries", pool_entries.size());

  fprintf(f, "\nRelocation entries:\n");
  fprintf(f, "%-8s | %-16s | %-12s | %-8s | %-24s\n",
          "OFFSET", "TYPE", "SYMBOL_ID", "ADDEND", "SYMBOL");
  fprintf(f, "---------|------------------|--------------|----------|--------------------------\n");
  for (RelocationEntry* relocation: relocatoin_entries) {
    fprintf(f, "%-8u | %-16s | %-12u | %-8u | %-24s\n",
            relocation->offset,
            relocation_type_to_string_for_debug(relocation->type),
            relocation->symbol_ID,
            relocation->addend,
            relocation->symbol_name.c_str());
  }

  fprintf(f, "\nLiteral pool entries:\n");
  fprintf(f, "%-12s | %-24s | %-16s\n", "LITERAL", "SYMBOL", "ADDRESSES");
  fprintf(f, "-------------|--------------------------|----------------\n");
  for (LiteralPoolEntry* entry: pool_entries) {
    fprintf(f, "0x%-10X | %-24s | %-16zu\n",
            entry->literal,
            entry->symbol.empty() ? "-" : entry->symbol.c_str(),
            entry->addresses.size());
  }

  fprintf(f, "--------------------------------------------------\n");
}