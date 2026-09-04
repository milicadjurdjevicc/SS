#ifndef FORWARD_REFERENCE_HPP
#define FORWARD_REFERENCE_HPP

#include <string>

using namespace std;

enum ForwardReferenceType {DISPLACEMENT, RELOCATION};

class ForwardReference{

  friend class Assembler;

  string symbol_name;
  uint32_t address;
  string section;
  ForwardReferenceType type;

public:

  ForwardReference(string name, uint32_t addr, string s, ForwardReferenceType t){
    address = addr;
    symbol_name = name;
    section = s;
    type = t;
  }


};

class ExpressionSymbol{

  friend class EquExpression;
  friend class Assembler;
  
  string symbol;
  int sign;

public:

  ExpressionSymbol(string s, int si){
    symbol = s;
    sign = si;
  }
};

class EquExpression{
  
  friend class Assembler;

  string symbol_name;
  uint32_t value = 0;
  vector<ExpressionSymbol> symbols;

};


#endif