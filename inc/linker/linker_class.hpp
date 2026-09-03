#ifndef LINKER_CLASS_HPP
#define LINKER_CLASS_HPP

#include <iostream>
#include <vector>

#include "linker.hpp"
#include "linker_file.hpp"
#include "hex_map.hpp"
#include "../assembler/symbol_table.hpp"
#include "../assembler/section.hpp"

using namespace std;

class Linker{

  
  FILE * output_file;
  vector<SectionPlace*> section_places;
  vector<LinkerFile*> input_files;
  LinkerMode mode = LINKER_MODE_ERROR;

  SymbolTable* symbol_table;
  vector<Section*> sections;

  void write_relocatable_output();
  void write_hex_output();
  void write_structures();

  bool section_placement_valid();
  bool valid_symbols();

  void insert_section(ElfSectionHeader &section, LinkerFile * lf);
  void fixup_symbol(ElfSymbol entry, vector<ElfSectionHeader> sections);
  void fixup_relocation(ElfRelocation& relocation, ElfSectionHeader section, vector<ElfSymbol> symbols);

  uint32_t location_counter = 0;

public:

  bool error = false;
  string error_message = "";

  Linker(FILE * of, vector<SectionPlace*> sp, LinkerMode m){
    output_file = of;
    section_places = sp;
    symbol_table = new SymbolTable();
    mode = m;
  }


  void print_input_files();
  bool load_input_files(vector<string> input_file_paths);
  void link();

};

#endif