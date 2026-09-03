
#include <iostream>
#include <string>

#include "assembler_class.hpp"
#include "assembler.hpp"


int main(int argc, char **argv){
  string output_filename = "";
  string input_filename = "";
  string struct_filename = "";

  for (int i = 1;i <argc; i++){
    string arg = argv[i];
    if (arg == "-o"){
      i++;
      output_filename = argv[i];
    }
    else if (input_filename == ""){
      input_filename = argv[i];
    }
  }


  int slash_pos = input_filename.find_last_of('/');
  int dot_pos = input_filename.find_last_of('.');
  string file = input_filename.substr(slash_pos + 1, dot_pos - slash_pos - 1);
  if (output_filename == ""){
    output_filename = file + ".o";
  }
  output_filename = "output/" + output_filename;
  struct_filename = "output/" + file + ".out";


  yyin = fopen(input_filename.c_str(), "r");
  if (!yyin){
    cout << "Neuspesno otvaranje ulaznog fajla " << input_filename << endl;
    return 1;
  }

  FILE * output = fopen(output_filename.c_str(), "wb");
  if (!output){
    fclose(yyin);
    cout<< "Neuspesno otvaranje izlaznog fajla " << output_filename << endl;
    return 1;
  }

  assembler = new Assembler(output, struct_filename);

  int result = yyparse();

  fclose(yyin);
  fclose(output);

  if (result){
    cout<<"Postoji sintaksna greska u ulaznom fajlu" << endl;
    return 2;
  }
  if (assembler->error){
    cout<<"Postoji semanticka greska u ulaznom fajlu" << endl;
    return 3;
  }


  return 0;
}