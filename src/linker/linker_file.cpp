#include "linker_file.hpp"


LinkerFile::LinkerFile(FILE * file) {
  header = new ElfHeader();
  // read(file);
}

bool LinkerFile::read(FILE * file) {

  if (!file) {
    valid = false;
    return false;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    valid = false;
    return false;
  }

  long file_size = ftell(file);
  if (file_size < 0 || file_size < sizeof(ElfHeader)) {
    valid = false;
    return false;
  }

  rewind(file);
  if (fread(header, sizeof(ElfHeader), 1, file) != 1) {
    valid = false;
    return false;
  }

  if (memcmp(header->magic, "ELFL", 4) != 0) {
    valid = false;
    return false;
  }

  sections.clear();
  symbols.clear();
  relocations.clear();
  section_data.clear();

  if (header->section_count > 0) {
    if (header->section_headers_offset + header->section_count * sizeof(ElfSectionHeader) > file_size){
      valid = false;
      return false;
    }

    fseek(file, header->section_headers_offset, SEEK_SET);
    sections.resize(header->section_count);
    if (fread(sections.data(), sizeof(ElfSectionHeader), sections.size(), file) != sections.size()) {
      valid = false;
      return false;
    }
  }

  if (header->symbol_count > 0) {
    if (header->symbol_table_offset + header->symbol_count * sizeof(ElfSymbol) > file_size){
      valid = false;
      return false;
    }

    fseek(file, header->symbol_table_offset, SEEK_SET);
    symbols.resize(header->symbol_count);
    if (fread(symbols.data(), sizeof(ElfSymbol), symbols.size(), file) != symbols.size()) {
      valid = false;
      return false;
    }
  }

  size_t total_relocations = 0;
  for (ElfSectionHeader section : sections) {
    total_relocations += section.relocation_count;
  }

  if (total_relocations > 0) {
    relocations.resize(total_relocations);
    size_t relocation_index = 0;

    for (ElfSectionHeader section : sections) {
      if (section.relocation_count == 0) {
        continue;
      }

      if (section.relocation_offset + section.relocation_count * sizeof(ElfRelocation) > static_cast<uint32_t>(file_size)) {
        valid = false;
        return false;
      }
      fseek(file, section.relocation_offset, SEEK_SET);
      size_t count = section.relocation_count;
      if (fread(&relocations[relocation_index], sizeof(ElfRelocation), count, file) != count) {
        valid = false;
        return false;
      }
      relocation_index += count;
    }

  }

  section_data.resize(sections.size());
  for (size_t i = 0; i < sections.size(); ++i) {
    ElfSectionHeader section = sections[i];
    if (section.data_size == 0) {
      continue;
    }

    if (section.data_offset + section.data_size > static_cast<uint32_t>(file_size)) {
      valid = false;
      return false;
    }


    fseek(file, section.data_offset, SEEK_SET);
    section_data[i].resize(section.data_size);
    if (fread(section_data[i].data(), sizeof(uint8_t), section_data[i].size(), file) != section_data[i].size()) {
      valid = false;
      return false;
    }

  }

  valid = true;
  return true;
}

bool LinkerFile::read(string & path) {
  FILE * file = fopen(path.c_str(), "rb");
  if (!file) {
    valid = false;
    return false;
  }

  bool status = read(file);
  fclose(file);
  return status;
}

bool LinkerFile::is_valid() {
  return valid;
}

LinkerFile::~LinkerFile() {
  delete header;

}

void LinkerFile::print(){
  cout<<"Header: "<<endl;
  cout<<"Magic: "<<header->magic<<endl;
  cout<<"Version: "<<header->version<<endl;
  cout<<"Section Count: "<<header->section_count<<endl;
  cout<<"Section Headers Offset: "<<header->section_headers_offset<<endl;
  cout<<"Symbol Table Offset: "<<header->symbol_table_offset<<endl;
  cout<<"Symbol Count: "<<header->symbol_count<<endl;

  cout<<"Sections: "<<endl;
  for (ElfSectionHeader section : sections) {
    cout<<"\tName: "<<section.name<<endl;
    cout<<"\tIndex: "<<section.index<<endl;
    cout<<"\tData Offset: "<<section.data_offset<<endl;
    cout<<"\tData Size: "<<section.data_size<<endl;
    cout<<"\tRelocation Offset: "<<section.relocation_offset<<endl;
    cout<<"\tRelocation Count: "<<section.relocation_count<<endl;
  }

  cout<<"Symbols: "<<endl;
  for (ElfSymbol symbol : symbols) {
    cout<<"\tName: "<<symbol.name<<endl;
    cout<<"\tID: "<<symbol.id<<endl;
    cout<<"\tValue: "<<symbol.value<<endl;
    cout<<"\tSize: "<<symbol.size<<endl;
    cout<<"\tSection Index: "<<symbol.section_index<<endl;
    cout<<"\tType: "<<symbol.type<<endl;
    cout<<"\tBind: "<<symbol.bind<<endl;
  }

  cout<<"Relocations: "<<endl;
  for (ElfRelocation  relocation : relocations) {
    cout<<"\tSection Index: "<<relocation.section_index<<endl;
    cout<<"\tOffset: "<<relocation.offset<<endl;
    cout<<"\tType: "<<relocation.type<<endl;
    cout<<"\tSymbol ID: "<<relocation.symbol_id<<endl;
    cout<<"\tAddend: "<<relocation.addend<<endl;
  }

  cout<<"------------------------------"<<endl;
  
}
