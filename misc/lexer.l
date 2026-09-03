
%{
#include "parser.tab.h"
%}

%%

halt      { return HALT; }
int       { return INT; }
iret      { return IRET; }
call      { return CALL; }
ret       { return RET; }
jmp       { return JMP; }
beq       { return BEQ; }
bne       { return BNE; }
bgt       { return BGT; }
push      { return PUSH; }
pop       { return POP; }
xchg      { return XCHG; }
add       { return ADD; }
sub       { return SUB; }
mul       { return MUL; }
div       { return DIV; }
not       { return NOT; }
and       { return AND; }
or        { return OR; }
xor       { return XOR; }
shl       { return SHL; }
shr       { return SHR; }
ld        { return LD; }
st        { return ST; }
csrrd     { return CSRRD; }
csrwr     { return CSRWR; }

".global"   { return GLOBAL; }
".extern"   { return EXTERN; }
".section"  { return SECTION; }
".word"     { return WORD; }
".skip"     { return SKIP; }
".ascii"    { return ASCII; }
".equ"      { return EQU; }
".end"      { return END; }

"."       { return DOT; }
":"       { return COLON; }
"$"       { return DOLLAR; }
"["       { return LBRACKET; } 
"]"       { return RBRACKET; } 
"+"       { return PLUS; }
"-"       { return MINUS; }
#[^\r\n]* { return COMMENT; }
\"        { return QUOTE; }
","       { return COMMA; }

"%r"([0-9]|1[0-5])   { yylval.num = atoi(yytext + 2);
                        return REGISTER; }
"%pc"                { yylval.num = 15;
                        return REGISTER; }
"%sp"                { yylval.num = 14;
                        return REGISTER; }

"%status"           { yylval.num = 0; return CSR; }
"%handler"          { yylval.num = 1; return CSR; }
"%cause"            { yylval.num = 2; return CSR; }


"0x"[0-9a-fA-F]+      { yylval.str = strdup(yytext); return HEX_NUMBER; }
[0-9]+              { yylval.num = atoi(yytext); return NUMBER; }
[a-zA-Z][a-zA-Z0-9_]* { yylval.str = strdup(yytext); return SYMBOL; }
\".*\"              { yylval.str = strdup(yytext); return STRING; }

\r?\n     { return NEWLINE; }
[ \t]+    { }
.         { return yytext[0]; }

%%

int yywrap() {
    return 1;
}