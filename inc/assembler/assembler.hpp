#ifndef ASSEMBLER_HPP
#define ASSEMBLER_HPP

using namespace std;

int yyparse(void);
extern FILE *yyin;

Assembler * assembler;

int main(int argc, char** argv);

#endif