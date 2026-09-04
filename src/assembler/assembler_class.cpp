#include "assembler_class.hpp"
#include "elf_structures.hpp"
#include <iomanip>
#include <iostream>

//direktive

void Assembler::ascii(string s){
  if (ended || error) return;
  cout<<"ascii"<<endl;
  string s_stripped = s.substr(1, s.length() - 2);
  const uint8_t * string_to_code = reinterpret_cast<const uint8_t*>(s_stripped.data());
  current_section->insert_code(s_stripped.length(), string_to_code, false);
}

void Assembler::end(){
  cout <<"end"<<endl;
  ended = true;

  for (EquExpression* expression: equ_expressions){
    cout<<expression->symbol_name << " i "  << expression->symbols.size() <<  endl;
    if (!expression->symbols.size()) {
      //ako su samo brojne vrednosti, nema simbola i relokacionih zapisa
      SymbolTableEntry * entry = symbol_table->exist_name(expression->symbol_name);
      entry->value = expression->value;
      continue;
    }

    vector<int> section_counter;
    for (Section* section: sections){
      section_counter.push_back(0);
    }
    uint32_t addend = 0;

    //prebroji koliko puta se svaka sekcija pojavljuje u izrazu
    for (ExpressionSymbol symbol: expression->symbols){
      SymbolTableEntry * entry = symbol_table->exist_name(symbol.symbol);
      if (!entry){
        error = true;
        continue;
      }
      section_counter[entry->index-1] += symbol.sign; 
      cout<<"Uvecano " <<section_counter[entry->index-1]<<endl;
      addend += symbol.sign * entry->value;
      cout<<"addend: "<<addend<<endl;
    }
    
    int section_count = 0;
    for (int i = 0; i < section_counter.size(); i++){
      if (section_counter[i] != 0){
        section_count++;
      }
    }
    if (section_count > 1){
      cout<<"greskica"<<endl;
      error = true;
      continue;
    }

    if (section_count == 0){
      SymbolTableEntry * entry = symbol_table->exist_name(expression->symbol_name);
      entry->value = addend;
      continue;
    }

  };

  fixup_forward_references();
  current_section->fixup_pool();
  fixup_relocation();

  write_output();
  write_structures();

}

void Assembler::equ(string symbol){
  cout<<"equ"<<endl;
  if (ended || error) return;
  current_equ_expression->symbol_name = symbol;
  equ_expressions.push_back(current_equ_expression);
  symbol_table->insert_entry(symbol, current_section->index, 0, 0, NOTYPE, LOCAL); 
  current_equ_expression = nullptr;

}

void Assembler::extern_(){
  if (ended||error) return;
  cout<<"extern"<<endl;
  for (string symbol_name: symbol_list){
    SymbolTableEntry* existing = symbol_table->exist_name(symbol_name);
    if (existing){
      if (existing->bind != GLOB){
        existing->bind = GLOB;
        continue;
      }
      error = true;
      continue;
    }
    //0 za  index znaci nedefinisano
    int status = symbol_table->insert_entry(symbol_name, 0, 0, 0, NOTYPE, GLOB);
    if (status) {
      error = true;
      return;
    }
  }
  symbol_list.clear();
}

void Assembler::global(){
  if (ended||error) return;
  cout<<"global"<<endl;
  for (string symbol_name: symbol_list){
    SymbolTableEntry* existing = symbol_table->exist_name(symbol_name);
    if (existing){
      if (existing->bind != GLOB){
        existing->bind = GLOB;
        continue;
      }
      error = true;
      continue;
    }
    int status = symbol_table->insert_entry(symbol_name, 0, 0, 0, NOTYPE, GLOB);
    if (status) {
      error = true;
      return;
    }
  }

  symbol_list.clear();
}

void Assembler::skip(){
  if (ended||error) return;
  cout<<"skip"<<endl;
  current_section->insert_code(number, new uint8_t[number]());

}

void Assembler::word(string kind, string symbol){
  if (ended||error) return;
  cout<<"word"<<endl;
  if (kind == "s"){
    // cout << "word "<< symbol << endl;
    uint32_t symbol_num = 0;
    SymbolTableEntry * entry = symbol_table->exist_name(symbol);
    //ako ne postoji simbol, napise se forward referencing zapis i onda relokacioni
    if (!entry){
      // ForwardReference* reference = new ForwardReference(symbol, current_section->location_counter, current_section->name);
      // forward_references.push_back(reference);
    }
    else{
      symbol_num = entry->ID;
      //ako postoji, onda samo relokacioni
      insert_relocation_entry(current_section, entry, 0);
      current_section->insert_code(4, new uint8_t[4]{0,0,0,0});
    }

  }
  else{
    //samo se upise u code trenutne sekcije vrednost koja je u number i uveca write address
    current_section->insert_code(4, new uint8_t[4]{
                (uint8_t)((number >> 24) & 0xFF), 
                (uint8_t)((number >> 16) & 0xFF), 
                (uint8_t)((number >> 8) & 0xFF), 
                (uint8_t)(number & 0xFF)}
    );
  }
}

void Assembler::section(string name){
  if (ended||error) return;
  cout<<"section"<<endl;

  if (current_section) current_section->fixup_pool();

  int status = symbol_table->insert_entry(name, 0, 0, 0, SCTN, LOCAL, true);
  if (status)  {
    error = true;
    return;
  }

  SymbolTableEntry * entry = symbol_table->exist_name(name);
  current_section = new Section(name, entry->index, sections.size()+1);
  sections.push_back(current_section);
}

//labela

void Assembler::label(string name){
  // cout<<"label"<<endl;
  if (ended || error) return;
  if (!current_section){
    error = true;
    return;
  }

  int status = symbol_table->insert_entry(name, current_section->index, 0, current_section->location_counter, NOTYPE, LOCAL);
  if (status) {
    error = true;
    return;
  }
}

//pomocne

void Assembler::set_displacement(string symbol){
  if (ended || error) return;
  if (symbol == ""){
    displacement = number;
  }
  else{
    SymbolTableEntry * entry = symbol_table->exist_name(symbol);
    if (!entry){
      ForwardReference* reference = new ForwardReference(symbol, current_section->location_counter, current_section->name, DISPLACEMENT);
      forward_references.push_back(reference);
      displacement = 0;
    }
    else{
      displacement = entry->value;
    }
  }
  if (displacement >= (2<<12)){
    error = true;
    return;
  }
  
}

void Assembler::fixup_forward_references(){
  for(ForwardReference * reference: forward_references){
    SymbolTableEntry * entry = symbol_table->exist_name(reference->symbol_name);
    if (!entry){
      error = true;
      continue;
    }
    if (reference->type == DISPLACEMENT){
      if (entry->index == symbol_table->ABS){
        uint32_t disp = entry->value; 
        if (disp >= (2<<12)){
          error = true;
          continue;
        }
        current_section->code[reference->address] = disp & 0xFF;
        current_section->code[reference->address + 1] = (disp >> 8) & 0xFF;
      }
      else error = true;
    }
  }
  forward_references.clear();
}

void Assembler::fixup_relocation(){
  for (Section * section: sections){
    for (RelocationEntry * entry: section->relocatoin_entries){
      SymbolTableEntry * symbol_entry = symbol_table->exist_name(entry->symbol_name);
      if (!symbol_entry){
        error = true;
        continue;
      }
      entry->symbol_ID = symbol_entry->ID;
      
      if (symbol_entry->type == SCTN){
        entry->type = GLOB_RELOC;
      }
      else if (symbol_entry->bind == LOCAL){
        entry->type = LOC_RELOC;
        entry->symbol_ID = symbol_entry->index;
        entry->addend += symbol_entry->value;
      }
      
    }
  }
}

void Assembler::extend_symbol_list(string symbol){
  if (ended || error) return;
  symbol_list.push_back(symbol);

}


void Assembler::load_number(int n){
  number = n;
}

void Assembler::load_hex_number(string h){
  number = stoul(h, nullptr, 16);
}

void Assembler::insert_command(uint8_t byte3, uint8_t byte2, uint8_t byte1, uint8_t byte0){
  current_section->insert_code(4, new uint8_t[4] {byte0, byte1, byte2, byte3});
}

void Assembler::insert_pool_entry(string symbol){
  current_section->insert_pool_entry(current_section->location_counter, number, symbol);
  //proveri da li postoji ovaj simbol, mozda treba da se ubaci i forward reference
  if (symbol == "") return;
  SymbolTableEntry * entry = symbol_table->exist_name(symbol);
  if (entry) return;
  // ForwardReference * new_entry = new ForwardReference(symbol, current_section->location_counter, current_section->name);
  // forward_references.push_back(new_entry);
}

void Assembler::set_modificator(Addressing_type at, uint8_t r){
  switch(at){
    case(IMM): {
      mod_st = 0xFF;
      mod_jmp = 0;
      mod_ld = 2;
      mod_call = 0;
      break;
    }
    case(REGDIR):{
      mod_st = 0;
      mod_jmp = 0;
      mod_ld = 1;
      mod_call = 0;
      break;
    }
    case(MEMDIR):{
      mod_st = 2;
      mod_jmp = 8;
      mod_ld = 2;
      mod_call = 1;
      break;
    }
    case(REGIND):
    case(REGINDPOM):{
      mod_st = 0;
      mod_jmp = 8;
      mod_ld = 2;
      mod_call = 1;
      break;
    }
  }
  reg = r;
  mode = at;
}

void Assembler::insert_relocation_entry(Section* section, SymbolTableEntry* entry, int addend){
    section->insert_relocation_entry(GLOB_RELOC, entry->name, addend, entry->ID, section->location_counter);
}

//naredbe

void Assembler::halt(){
  if (ended||error) return;
  cout<<"halt"<<endl;
  insert_command(0,0,0,0);
}

void Assembler::int_(){
  if (ended||error) return;
  cout<<"int"<<endl;
  insert_command(16, 0, 0, 0);
}

void Assembler::iret(){
  if (ended||error) return;
  //mora prvo da dohvati status, pa tek onda pc
  //tako sto za dohvatanje statusa ne dira sp, ali za dohvatanje pc sp duplo pomera
  cout<<"iret"<<endl;
  //0b1001 0b0110 | 0x0(status) 0x0 | 0xe(sp) 0x0 | 0x04
  insert_command(0x96, 0x00, 0xE0, 0x04);
  //0b1001 0b0011 | 0xF(pc) 0xe(sp) | 0x0 0x0 | 0x08
  insert_command(0x93, 0xFE, 0x00, 0x08);
}

void Assembler::call(){
  if (ended||error) return;
  cout<<"call"<<endl;
  //0b0010 0x(mod_call) | 0x(reg) 0x0(pc) | 0x0 0x(disp) | 0x(disp) 
  insert_command(0x20 | mod_call, reg <<4 | 0xF, displacement>>8, displacement & 0xFF);
}

void Assembler::ret(){
  if (ended||error) return;
  cout<<"ret"<<endl;
  //treba ld pc, sp pa onda i sp = sp + 4
  // 1001 0011 | 1111 1110 | 0000 0000 | 0000 0100
  insert_command(0x93, 0xFE, 0, 4);
}

void Assembler::jump(){
  if (ended||error) return;
  cout<<"jump"<<endl;
  //jump operand
  //0b0011 0b(mod_jmp) | 0x(reg) 0x(pc) | 0x00 | 0x00
  insert_command(0x30 | mod_jmp, 0xF0, displacement>>8, displacement & 0xFF);
}

void Assembler::beq(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"beq"<<endl;
  //0b0011 0b(mod_jmp | 1) | 0x(pc) 0x(reg2) | ox(reg2) 0x0 | 0x00
  insert_command(0x31 | mod_jmp, 0xF0 | reg2, (reg1<<4)|(displacement>>8), displacement & 0xFF);
}

void Assembler::bne(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"bne"<<endl;
  //0b0011 0b(mod_jmp | 2) | 0x(pc) 0x(reg2) | ox(reg2) 0x0 | 0x00
  insert_command(0x32 | mod_jmp, 0xF0 | reg2, (reg1<<4)|(displacement>>8), displacement & 0xFF);
}

void Assembler::bgt(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"bgt"<<endl;
  //0b0011 0b(mod_jmp | 3) | 0x(pc) 0x(reg2) | ox(reg2) 0x0 | 0x00
  insert_command(0x33 | mod_jmp, 0xF0 | reg1, (reg2<<4)|(displacement>>8), displacement & 0xFF);
}

void Assembler::push(uint8_t reg){
  if (ended||error) return;
  cout<<"push"<<endl;
  //0b1000 0001 | 0x1110(sp) 0x0000 | 0xX(reg) 0xF | 0x1111 0x1100 (-4)
  insert_command(0x81, 0xE0, (reg<<4) | 0xF, 0xFC);
}

void Assembler::pop(uint8_t reg){
  if (ended||error) return;
  cout<<"pop"<<endl;
  //0b1001 0b0011 | 0xX(reg) 0xE | 0x00 | 0x04
  insert_command(0x93, (uint8_t)((reg<<4) + 0xE), 0, 4);
  
}

void Assembler::xchg(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"xchg"<<endl;
  //0b0100 0b0000 | 0b0000 0xX(reg1) | 0xX (reg2) 0x0 | 0x00
  insert_command(0x40, reg1, reg2<<4, 0);
}

void Assembler::add(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"add"<<endl;
  //0b0101 0b0000 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x50, (reg2 << 4) | reg2, reg1<<4, 0);
}

void Assembler::sub(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"sub"<<endl;
  //0b0101 0b0001 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x51, (reg2 << 4) | reg2, reg1<<4, 0);
}

void Assembler::mul(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"mul"<<endl;
  //0b0101 0b0010 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x52, (reg2 << 4) | reg2, reg1<<4, 0);
}

void Assembler::div(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"div"<<endl;
  //0b0101 0b0011 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x53, (reg2 << 4) | reg2, reg1<<4, 0);
}

void Assembler::not_(uint8_t reg){
  if (ended||error) return;
  cout<<"not"<<endl;
  //0b0110 0b0000 | 0xreg 0xreg | 0x00 | 0x00
  insert_command(0x60, (reg<<4) + reg, 0, 0);
}

void Assembler::and_(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"and"<<endl;
  //0b0110 0b0001 | 0xreg2 0xreg2 | 0xreg1 0x0 | 0x00
  insert_command(0x61, (reg2<<4) + reg2, reg1<<4, 0);
}

void Assembler::or_(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"or"<<endl;
  //0b0110 0b0010 | 0xreg2 0xreg2 | 0xreg1 0x0 | 0x00
  insert_command(0x62, (reg2<<4) + reg2, reg1<<4, 0);
}
  
void Assembler::xor_(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"xor"<<endl;
  //0b0110 0b0011 | 0xreg2 0xreg2 | 0xreg1 0x0 | 0x00
  insert_command(0x63, (reg2<<4) + reg2, reg1<<4, 0);
}
  
void Assembler::shl(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout <<"shl"<<endl;
  //0b0111 0b0000 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x70, (reg2<<4) +  reg2, reg1<<4, 0);
}
  
void Assembler::shr(uint8_t reg1, uint8_t reg2){
  if (ended||error) return;
  cout<<"shr"<<endl;
  //0b0111 0b0001 | 0xreg2 0xreg2 | 0xreg1 0x0| 0x00
  insert_command(0x71,  (reg2<<4) +  reg2, reg1<<4, 0);
}

void Assembler::ld(uint8_t reg){
  if (ended||error) return;
  cout<<"ld"<<endl;
  if (mode == IMM || mode == MEMDIR) this->reg = 0xF;

  //0b1001 0b(mod_ld) | 0x(reg) 0x(this->reg) | 0x00 | 0x00
  insert_command(0x90 | mod_ld, reg<<4 | this->reg, (displacement>>8), displacement & 0xFF);

  if (mode == MEMDIR){
    //ovako je u ciljnom registru adresa, treba da se dohvati sada odatle vrednost i da se smesti
    //0b1001 0b0010 | 0x(reg) 0x(reg) | 0x00 | 0x00
    insert_command(0x92, reg<<4 | reg, 0, 0);
  }
}

void Assembler::st(uint8_t reg){
  if (ended||error) return;
  cout<<endl<<"st"<<endl;
  if (mod_st == 0xFF) {
    error = true;
    return;
  }
  uint8_t reg_b = 0;
  if (mode == IMM || mode == MEMDIR) reg_b = 0xF;
  //0b1000 0b0000 | 0x(this->reg) 0x0 | 0x(reg) 0x0 | 0x00
  insert_command(0x80 | (mod_st), this->reg << 4 | reg_b, (reg<<4) | (displacement>>8), displacement & 0xFF);
}

void Assembler::csrrd(uint8_t csr, uint8_t reg){
  if (ended||error) return;
  cout<<"csrrd"<<endl;
  //0b1001 0b0000 | 0xreg 0xcsr(broj) | 0x00 | 0x00
  insert_command(0x90, (reg<<4) + csr, 0, 0);
}

void Assembler::csrwr(uint8_t reg, uint8_t csr){
  if (ended||error) return;
  cout<<"csrwr"<<endl;
  //0b1001 0b0100 | 0xcsr 0xreg | 0x00 | 0x00
  insert_command(0x94, (csr<<4) + reg, 0, 0);
}

//ispis u output fajl

void Assembler::write_output() {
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

void Assembler::write_structures(){
  FILE * f = fopen(struct_filename.c_str(), "w");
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

}

//equ

void Assembler::new_expression(string symbol){
  if (ended || error) return;
  current_equ_expression = new EquExpression();
  if (symbol == ""){
    current_equ_expression->value = number;
  }
  else{
    ExpressionSymbol new_symbol = {symbol, 1};
    current_equ_expression->symbols.push_back(new_symbol);
  }
}

void Assembler::add_expression(string symbol){
  if (ended || error) return;
  if (symbol == ""){
    current_equ_expression->value += number;
  }
  else{
    ExpressionSymbol new_symbol = {symbol, 1};
    current_equ_expression->symbols.push_back(new_symbol);
  }
}

void Assembler::sub_expression(string symbol){
  if (ended || error) return;
  if (symbol == ""){
    current_equ_expression->value -= number;
  }
  else{
    ExpressionSymbol new_symbol = {symbol, -1};
    current_equ_expression->symbols.push_back(new_symbol);
  }
}