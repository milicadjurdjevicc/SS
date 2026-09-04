#include "linker_class.hpp"

bool Linker::load_input_files(vector<string> input_files){
  for (string name: input_files){
    FILE * file = fopen(name.c_str(), "rb");
    if (!file) {
      error = true;
      return false;
    }
    
    //pronadji mu startnu adresu
    uint32_t sa = 0;
    LinkerFile * lf = new LinkerFile(file);
    if (!lf->read(file)){
      return false;
    }
    this->input_files.push_back(lf);
  }
  return true;
}

void Linker::print_input_files(){
  for (LinkerFile * lf: input_files){
    if (!lf->is_valid()){
      error = true;
      continue;
    }
    lf->print();
  }
}

void Linker::fixup_relocation(ElfRelocation& relocation, ElfSectionHeader old_section, vector<ElfSymbol> symbols){
  //pronadji novu sekciju
  Section * new_section = nullptr;
  for (Section * s: this->sections){
    if (s->name == old_section.name){
      new_section = s;
      break;
    }
  }

  //pronadji stari simbol
  ElfSymbol old_symbol;
  for (ElfSymbol s: symbols){
    if (s.id == relocation.symbol_id){
      old_symbol = s;
      break;
    }
  }

  //sada pronadji novi simbol
  SymbolTableEntry * new_symbol = symbol_table->exist_name(old_symbol.name);

  //azurirati relokacioni zapis
  uint32_t new_offset = relocation.offset + old_section.relocation_fixup;
  uint32_t new_symbol_id = new_symbol->ID;
  relocation.offset = new_offset;
  relocation.symbol_id = new_symbol_id;

  if (relocation.type == LOC_RELOC){ 
    relocation.addend += old_section.relocation_fixup;
  }

  //a sada srediti kod u sekciji
  uint32_t reloc_value = new_symbol->value + relocation.addend;
  new_section->code[new_offset] = (reloc_value & 0xFF);
  new_section->code[new_offset+1] = ((reloc_value >> 8) & 0xFF);
  new_section->code[new_offset+2] = ((reloc_value >> 16) & 0xFF);
  new_section->code[new_offset+3] = ((reloc_value >> 24) & 0xFF);

  //sada ubaci i promenjeni relokacioni zapis
  new_section->insert_relocation_entry((RelocationType)relocation.type, old_symbol.name, relocation.addend, new_symbol_id, relocation.offset);
}

void Linker::insert_section(ElfSectionHeader &section, LinkerFile * lf){

  //proveri da li je sekcija tog imena vec ubacena
  Section *s = nullptr;
  for (Section * sec: sections){
    if (sec->name == section.name){
      s = sec;
      //onda naznaci da na lc nadjene sekcije treba da se sredjuju relokacioni zapisi nove sekcije
      section.relocation_fixup = sec->location_counter;
      break;
    }
  }

  if (!s){
    //treba napraviti novu sekciju
    //bice potrebno prilikom ubacivanja u tabelu simbola, srediti indeks sekcije
    s = new Section(section.name, 0, sections.size()+1);
    sections.push_back(s);
  }

  //u svakom slucaju treba ubaciti kod sekcije u s
  s->insert_code_linker(section.data_size, lf->section_data[section.section_num-1]);

}

bool Linker::section_placement_valid(){
  if (mode == LINKER_MODE_RELOC) return true;
  //prvo dodaj start_adress za sekcije za koje je to navedeno
  //i pronadji najvisu slobodnu adresu gde ce se smestati ostale sekcije
  uint32_t next_location = 0;
  for (SectionPlace * sp: section_places){
    for (Section * s: sections){
      if (s->name == sp->name){
        s->start_address = sp->address;
        s->set_start_address = true;
        if (s->start_address + s->location_counter > next_location){
          next_location = s->start_address + s->location_counter;
        }
        break;
      }
    }
  }

  //onda proveri da li se te sekcije preklapaju
  for (Section * s1: sections){
    if (!s1->set_start_address) continue;
    for (Section * s2: sections){
      if (!s2->set_start_address) continue;
      if (s1 == s2) continue;
      if (s1->start_address < s2->start_address && 
          s1->start_address + s1->location_counter > s2->start_address){
        error = true;
        error_message = "Sekcije se preklapaju";
        return false;
      }
    }
  }

  //sada svim ostalim sekcijama dodeliti adresu
  for (Section * s: sections){
    if (!s->set_start_address){
      s->start_address = next_location;
      next_location += s->location_counter;
    }
  }

  return true;
}

bool Linker::valid_symbols(){
  if (mode == LINKER_MODE_RELOC) return true;
  for (SymbolTableEntry * entry: symbol_table->entries){
    if (entry->name[0] == '\0') continue;
    if (entry->index == 0){
      error = true;
      cout<<"Neddefinisan simbol: "<<entry->name<<endl;
      error_message = "Neddefinisan simbol";
      return false;
    }
  }
  return true;
}

void Linker::fixup_symbol(ElfSymbol symbol, vector<ElfSectionHeader> sections){
  //prvo pronadji staru sekciju iz ulaznog fajla
  if (symbol.section_index == 0) {
    symbol_table->insert_entry(symbol.name, 0, symbol.size, symbol.value, (SymbolType)symbol.type, (BindType)symbol.bind);
    return;
  }
  ElfSectionHeader old_section;
  for (ElfSectionHeader sec: sections){
    if (sec.index == symbol.section_index){
      old_section = sec;
      break;
    }
  }

  //zatim nadji novu sekciju linkera
  Section * new_section = nullptr;
  for (Section * s: this->sections){
    if (s->name == old_section.name){
      new_section = s;
      break;
    }
  }
  //na kraju moze da se odredi vrednost simbola
  uint32_t new_value = symbol.value + new_section->start_address + old_section.relocation_fixup;
  //ubacuje se, ali ako vec postoji to ime, prijavice se 
  SymbolTableEntry * entry = symbol_table->exist_name(symbol.name);
  if (entry && entry->index != 0){
    error = true;
    error_message = "Visestruko definisanje simbola";
    return;
  }
  symbol_table->insert_entry(symbol.name, new_section->index, symbol.size, new_value, (SymbolType)symbol.type, (BindType)symbol.bind);
}

void Linker::link(){
  //prvo prolazi kroz sve sekcije i proverava placement
  for (LinkerFile * lf: input_files){
    for (ElfSectionHeader &section: lf->sections){
      insert_section(section, lf);
    }
  }

  //sada ce da se proveri da li sve sekcije mogu da se rasporede
  if (!section_placement_valid()) return;

  //prvo dodaj sve sekcije u tabelu simbola i sredi im indeks
  for (Section * s: sections){
    symbol_table->insert_entry(s->name, 0, 0, s->start_address, SCTN, LOCAL, true);
    SymbolTableEntry * entry = symbol_table->exist_name(s->name);
    s->index = entry->index;
 }

  //sada se prolazi kroz sve tabele simbola
  for (LinkerFile * lf: input_files){
    for (ElfSymbol symbol: lf->symbols){
      if (symbol.bind == LOCAL) continue;
      if (symbol.name[0] == '\0') continue;
      fixup_symbol(symbol, lf->sections);
    }
  }

  //proveri sada da li su svi simboli razreseni
  if (error) return;
  if (!valid_symbols()) return;


  //sada se prolazi kroz sve relokacione zapise
  for (LinkerFile * lf: input_files){
    for (ElfSectionHeader section: lf->sections){
      for (ElfRelocation &relocation: lf->relocations){
        if (relocation.section_index != section.index) continue;
        fixup_relocation(relocation, section, lf->symbols);
      }
    }
  }

  write_structures();
  //obrada je ista za oba moda, samao ako je reloc onda se dodaju relokacioni zapisi, i pravi se isti format obj fajla
  if (mode == LINKER_MODE_RELOC){
    write_relocatable_output();
  }
  //za hex mod, u fajl idu samo zapisi sa adresama
  else{
    write_hex_output();
  }

}

void Linker::write_relocatable_output() {
  if (!output_file) {
    error = true;
    return;
  }

  vector<ElfSectionHeader> section_headers;
  vector<ElfSymbol> symbols;
  vector<ElfRelocation> relocations;

  uint32_t section_headers_offset = sizeof(ElfHeader);

  uint32_t symbol_table_offset = section_headers_offset + sections.size() * sizeof(ElfSectionHeader);

  //cita se iz tabele simbola da upise u elf simbole
  for (SymbolTableEntry* entry : symbol_table->entries) {
    ElfSymbol symbol;
    strcpy(symbol.name, entry->name.c_str());
    symbol.id = entry->ID;
    symbol.value = entry->value;
    symbol.size = entry->size;
    symbol.section_index = entry->index;
    symbol.type = entry->type;
    symbol.bind = entry->bind;

    symbols.push_back(symbol);
  }

  uint32_t relocation_table_offset = symbol_table_offset + symbols.size() * sizeof(ElfSymbol);

  uint32_t current_relocation_offset = relocation_table_offset;

  //isto i za sekcije i relokacione zapise
  for (Section* section : sections) {
    ElfSectionHeader section_header;

    strcpy(section_header.name, section->name.c_str());
    section_header.index = section->index;
    section_header.data_size = section->code.size();
    section_header.relocation_fixup = section->relocation_fixup;
    section_header.section_num = section->section_num;

    for (RelocationEntry* relocation : section->relocatoin_entries) {
      ElfRelocation output_relocation;

      output_relocation.section_index = section->index;
      output_relocation.offset = relocation->offset;
      output_relocation.type = relocation->type;
      output_relocation.symbol_id = relocation->symbol_ID;
      output_relocation.addend =relocation->addend;

      relocations.push_back(output_relocation);
    }

    section_header.relocation_offset = current_relocation_offset;
    section_header.relocation_count =section->relocatoin_entries.size();

    current_relocation_offset += section_header.relocation_count * sizeof(ElfRelocation);

    section_headers.push_back(section_header);
  }

  uint32_t data_offset = relocation_table_offset + relocations.size() * sizeof(ElfRelocation);

  //spaja sav kod sekcija
  for (size_t i = 0; i < sections.size(); ++i) {
    section_headers[i].data_offset = data_offset;
    data_offset += section_headers[i].data_size;
  }

  ElfHeader header;
  memcpy(header.magic, "ELFL", 4);
  header.version = 1;
  header.section_count = sections.size();
  header.section_headers_offset = section_headers_offset;
  header.symbol_table_offset = symbol_table_offset;
  header.symbol_count = symbols.size();

  rewind(output_file);

  fwrite(&header, sizeof(header), 1, output_file);

  fwrite(section_headers.data(),sizeof(ElfSectionHeader),section_headers.size(),output_file);

  fwrite(symbols.data(),sizeof(ElfSymbol),symbols.size(),output_file);

  fwrite(relocations.data(),sizeof(ElfRelocation),relocations.size(),output_file);

  for (Section* section : sections) {
    fwrite(section->code.data(), sizeof(uint8_t), section->code.size(), output_file);
  }

  fflush(output_file);
}

void Linker::write_hex_output(){
  if (!output_file) {
    error = true;
    return;
  }

  vector<HexMap> hex_map;

  for (Section * section: sections) {
    if (section->code.empty()) {
      continue;
    }

    uint32_t offset = 0;
    while (offset < section->code.size()) {
      HexMap entry;
      entry.start_address = section->start_address + offset;
      entry.byte_count = 0;

      while (entry.byte_count < 8 && offset + entry.byte_count < section->code.size()) {
        entry.byte[entry.byte_count] = section->code[offset + entry.byte_count];
        ++entry.byte_count;
      }

      hex_map.push_back(entry);
      offset += entry.byte_count;
    }
  }

  for (HexMap entry: hex_map) {
    fwrite(&entry, sizeof(entry), 1, output_file);
  }

  fflush(output_file);
}

void Linker::write_structures(){

  FILE * f = fopen("output/program.out", "w");
  if (!f) {
    error = true;
    return;
  }
  fwrite("TABELA SIMBOLA:\n", 17, 1, f);
  fwrite("--------------------------------------------------\n", 51, 1, f);
  symbol_table->print(f);

  fwrite("--------------------------------------------------\n", 51, 1, f);
  fwrite("SEKCIJE:\n", 10, 1, f);
  fwrite("--------------------------------------------------\n", 51, 1, f);
  for (Section* section: sections){
    section->print(f);
  }

  fwrite("--------------------------------------------------\n", 51, 1, f);
  fwrite("CODE:\n", 7, 1, f);
  fwrite("--------------------------------------------------\n", 51, 1, f);
  vector<HexMap> hex_map;

  for (Section * section: sections) {
    if (section->code.empty()) {
      continue;
    }

    uint32_t offset = 0;
    while (offset < section->code.size()) {
      HexMap entry;
      entry.start_address = section->start_address + offset;
      entry.byte_count = 0;

      while (entry.byte_count < 8 && offset + entry.byte_count < section->code.size()) {
        entry.byte[entry.byte_count] = section->code[offset + entry.byte_count];
        ++entry.byte_count;
      }

      hex_map.push_back(entry);
      offset += entry.byte_count;
    }
  }

  for (HexMap entry: hex_map) {
    fprintf(f, "%08X:", entry.start_address);
    for (int i = 0; i < entry.byte_count; ++i) {
      fprintf(f, " %02X", entry.byte[i]);
    }
    fprintf(f, "\n");
  }

  fflush(f);

}