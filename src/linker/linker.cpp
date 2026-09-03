#include "linker.hpp"
#include "linker_class.hpp"

#include <iostream>
#include <vector>
#include <regex>

int main(int argc, char **argv){

  string output_filename = "program.hex"; 
  vector<string> input_files;
  regex placepattern(R"(-place=([a-zA-Z][a-zA-Z0-9_]*)@(0x[0-9A-Fa-f]*))");
  smatch match;
  vector<SectionPlace *> section_places;

  LinkerMode mode = LINKER_MODE_ERROR; 
  for (int i = 1; i < argc; ++i) {

    string arg = argv[i];

    if (arg == "-hex"){
      if (mode){
        cout<<"GRESKA! Mora se navesti tacno jedna od -hex i -reloc opcija!"<<endl;
        return 1;
      }
      mode = LINKER_MODE_HEX;
      continue;
    }
    if (arg == "-relocatable"){
      if (mode){
        cout<<"GRESKA! Mora se navesti tacno jedna od -hex i -reloc opcija!"<<endl;
        return 1;
      }
      output_filename = "program.o";
      mode = LINKER_MODE_RELOC;
      continue;
    }
    if (arg == "-o"){
      if (i + 1 >= argc){
        cout<<"GRESKA! Ocekivano ime izlaznog fajla nakon -o!"<<endl;
        return 1;
      }
      output_filename = argv[++i];
      continue;
    }
    if (regex_match(arg, placepattern)){
      regex_match(arg, match, placepattern);
      string section_name = match[1];
      uint32_t address = stoul(match[2], nullptr, 16);
      SectionPlace* sp = new SectionPlace(section_name, address); 
      section_places.push_back(sp);
      continue;
    }
    input_files.push_back("output/" + arg);
  }

  if (mode == LINKER_MODE_ERROR){
    cout<<"GRESKA! Mora se navesti tacno jedna od -hex i -reloc opcija!"<<endl;
    return 1;
  }

  output_filename = "output/" + output_filename;

  FILE * output_file = fopen(output_filename.c_str(), "wb");
  if (!output_file){
    cout<<"GRESKA! Neuspesno otvaranje izlaznog fajla: "<<output_filename<<endl;
    return 1;
  }


  Linker * linker = new Linker(output_file, section_places, mode);
  linker->load_input_files(input_files);

  linker->link();

  if (linker->error){
    cout<<"GRESKA! "<<linker->error_message<<endl;
    fclose(output_file);
    return 1;
  }

  fclose(output_file);

  return 0;
}