#ifndef ASSEMBLER_CLASS_HPP
#define ASSEMBLER_CLASS_HPP

#include "symbol_table.hpp"
#include "section.hpp"
#include "forward_reference.hpp"
#include <iostream>
#include <vector>

using namespace std;

enum Addressing_type {IMM, MEMDIR, REGDIR, REGIND, REGINDPOM};

class Assembler{

  FILE * output_file;

  SymbolTable* symbol_table;

  vector<string> symbol_list;
  

  bool ended = false;

  // ako nije deklarisao sekciju, ne moze da ide kod 
  Section* current_section = nullptr;
  vector<Section*> sections;
  vector<ForwardReference*> forward_references;

  void fixup_forward_references();
  void fixup_relocation();
  void insert_command(uint8_t byte3, uint8_t byte2, uint8_t byte1, uint8_t byte0);
  void insert_relocation_entry(Section* section, SymbolTableEntry* entry, int addend = 0);

  uint32_t number;
  uint8_t reg = 0;
  uint32_t displacement = 0;
  uint8_t mod_jmp = 0, mod_ld = 0, mod_st = 0, mod_call = 0;

  string struct_filename;
  Addressing_type mode;

  vector<EquExpression*> equ_expressions;
  EquExpression* current_equ_expression = nullptr;

public:

  bool error = false;

  Assembler(FILE * of, string sf){
    output_file = of;
    symbol_table = new SymbolTable();
    ended = false;
    struct_filename = sf;
  }

  void end();
  void global();
  void extern_();
  void skip();
  void ascii(string s);
  void equ(string n);
  void word(string kind, string symbol);
  void section(string name);

  void label(string name);

  void extend_symbol_list(string symbol);

  void insert_pool_entry(string symbol);

  void load_number(int n);
  void load_hex_number(string h);

  void set_modificator(Addressing_type at, uint8_t reg);
  void set_displacement(string symbol);

  void halt();
  void int_();
  void iret();
  void call();
  void ret();
  void jump();
  void beq(uint8_t reg1, uint8_t reg2);
  void bne(uint8_t reg1, uint8_t reg2);
  void bgt(uint8_t reg1, uint8_t reg2);

  void push(uint8_t reg);
  void pop(uint8_t reg);
  void xchg(uint8_t reg1, uint8_t reg2);
  void add(uint8_t reg1, uint8_t reg2);
  void sub(uint8_t reg1, uint8_t reg2);
  void mul(uint8_t reg1, uint8_t reg2);
  void div(uint8_t reg1, uint8_t reg2);
  void not_(uint8_t reg);
  void and_(uint8_t reg1, uint8_t reg2);
  void or_(uint8_t reg1, uint8_t reg2);
  void xor_(uint8_t reg1, uint8_t reg2);
  void shl(uint8_t reg1, uint8_t reg2);
  void shr(uint8_t reg1, uint8_t reg2);
  void ld(uint8_t reg);
  void st(uint8_t reg);
  void csrwr(uint8_t reg, uint8_t csr);
  void csrrd(uint8_t csr, uint8_t reg);

  void write_output();
  void write_structures();

  void new_expression(string symbol);
  void add_expression(string symbol);
  void sub_expression(string symbol);
};


extern Assembler* assembler;

#endif