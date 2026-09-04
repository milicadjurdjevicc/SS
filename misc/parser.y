%{
      
      #include "assembler_class.hpp"

      int yylex(void);
      void yyerror(const char *s);
%}

%union{
      int num;
      char *str;
}

%token DOT COLON DOLLAR PERCENT LBRACKET RBRACKET NEWLINE COMMA QUOTE
%token PLUS MINUS
%token COMMENT 
%token <num> REGISTER NUMBER CSR
%token <str> SYMBOL HEX_NUMBER STRING
%token GLOBAL EXTERN SECTION WORD SKIP ASCII EQU END
%token HALT INT IRET CALL RET JMP BEQ BNE BGT PUSH POP XCHG ADD SUB MUL DIV NOT AND OR XOR SHL SHR LD ST CSRRD CSRWR


%%

input: %empty
       |
       input line;
    
line: label code comment NEWLINE
      |
      label code NEWLINE
      |
      label comment NEWLINE
      |
      code comment NEWLINE
      |
      label NEWLINE
      |
      code NEWLINE
      |
      comment NEWLINE
      |
      NEWLINE
      {};

comment: COMMENT;

label: SYMBOL COLON
       { assembler-> label($1); };

code: directive
      |
      command
      ;


directive: GLOBAL symbol_list
            { assembler->global(); }
           |
           EXTERN symbol_list
            { assembler->extern_(); }
           |
           SECTION SYMBOL
            { assembler->section($2); }
           |
           WORD symbol_literal_list
           |
           SKIP number
            { assembler->skip(); }
           |
           ASCII STRING
            { assembler->ascii($2); }
           |
           EQU SYMBOL COMMA expression
            { assembler->equ($2); }
           |
           END
            {assembler->end(); }
           ;

command: HALT
          { assembler->halt(); }
         |
         INT
          { assembler->int_(); }
         |
         IRET
          { assembler->iret(); }
         |
         CALL jump_operand
          { assembler->call(); }
         |
         RET
          { assembler -> ret(); }
         |
         JMP jump_operand
          { assembler->jump(); }
         |
         BEQ REGISTER COMMA REGISTER COMMA jump_operand
          { assembler->beq($2, $4); }
         |
         BNE REGISTER COMMA REGISTER COMMA jump_operand
          { assembler->bne($2, $4); }
         |
         BGT REGISTER COMMA REGISTER COMMA jump_operand
          { assembler->bgt($2, $4); }
         |
         PUSH REGISTER
          { assembler->push($2);}
         |
         POP REGISTER
          { assembler->pop($2); }
         |
         XCHG REGISTER COMMA REGISTER
          { assembler->xchg($2, $4); }
         |
         ADD REGISTER COMMA REGISTER
          { assembler->add($2, $4); }
         |
         SUB REGISTER COMMA REGISTER
          { assembler->sub($2, $4); }
         |
         MUL REGISTER COMMA REGISTER
          { assembler->mul($2, $4); }
         |
         DIV REGISTER COMMA REGISTER
          { assembler->div($2, $4); }
         |
         NOT REGISTER
          { assembler->not_($2); }
         |
         AND REGISTER COMMA REGISTER
          { assembler->and_($2, $4); }
         |
         OR REGISTER COMMA REGISTER
          { assembler->or_($2, $4); }
         |
         XOR REGISTER COMMA REGISTER
          { assembler->xor_($2, $4);}
         |
         SHL REGISTER COMMA REGISTER
          { assembler->shl($2, $4); }
         |
         SHR REGISTER COMMA REGISTER
          { assembler->shr($2, $4); }
         |
         LD operand COMMA REGISTER
          { assembler->ld($4); }
         |
         ST REGISTER COMMA operand
          { assembler->st($2); }
         |
         CSRRD CSR COMMA REGISTER
          { assembler->csrrd($2, $4); }
         |
         CSRWR REGISTER COMMA CSR
          { assembler->csrwr($2, $4); }
         ;

operand: DOLLAR number
          { assembler -> insert_pool_entry("");
            assembler -> set_modificator(IMM, 0); }
         |
         DOLLAR SYMBOL
          { assembler -> insert_pool_entry($2); 
            assembler -> set_modificator(IMM, 0); }
         |
         number
          { assembler -> insert_pool_entry(""); 
            assembler -> set_modificator(MEMDIR, 0); }
         |
         SYMBOL
          { assembler -> insert_pool_entry($1); 
            assembler -> set_modificator(MEMDIR, 0); }
         |
         REGISTER
          { assembler -> set_modificator(REGDIR, $1); }
         |
         LBRACKET REGISTER RBRACKET
          { assembler -> set_modificator(REGIND, $2); }
         |
         LBRACKET REGISTER PLUS number RBRACKET
          { assembler -> set_displacement(""); 
            assembler -> set_modificator(REGINDPOM, $2); }
         |
         LBRACKET REGISTER PLUS SYMBOL RBRACKET
          { assembler -> set_displacement($4); 
            assembler -> set_modificator(REGINDPOM, $2); };

number: NUMBER
         { assembler -> load_number($1); }
        |
        HEX_NUMBER
         { assembler -> load_hex_number($1); };

jump_operand: number
               { assembler -> insert_pool_entry(""); 
                 assembler -> set_modificator(MEMDIR, 0); }
              |
              SYMBOL
               { assembler -> insert_pool_entry($1); 
                 assembler -> set_modificator(MEMDIR, 0); };

expression: number
             { assembler -> new_expression(""); }
            |
            SYMBOL
             { assembler -> new_expression($1); }
            |
            expression MINUS number
             { assembler -> sub_expression(""); }
            |
            expression MINUS SYMBOL
             { assembler -> sub_expression($3); }
            |
            expression PLUS number
             { assembler -> add_expression(""); }
            |
            expression PLUS SYMBOL
             { assembler -> add_expression($3); };

symbol_list: symbol_list COMMA SYMBOL
              { assembler->extend_symbol_list($3); }
             |
             SYMBOL
              { assembler->extend_symbol_list($1); };

symbol_literal_list: symbol_literal_list COMMA SYMBOL
                      { assembler-> word("s", $3); }
                     |
                     symbol_literal_list COMMA number
                      { assembler -> word("n", ""); }
                     |
                     SYMBOL
                      { assembler -> word("s", $1); }
                     |
                     number
                      { assembler -> word("n", ""); }
                     ;


%%

void yyerror(const char *s)
{
    printf("Greska: %s\n", s);
}
