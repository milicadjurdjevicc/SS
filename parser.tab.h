/* A Bison parser, made by GNU Bison 3.5.1.  */

/* Bison interface for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2020 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* Undocumented macros, especially those whose name start with YY_,
   are private implementation details.  Do not rely on them.  */

#ifndef YY_YY_PARSER_TAB_H_INCLUDED
# define YY_YY_PARSER_TAB_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int yydebug;
#endif

/* Token type.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    DOT = 258,
    COLON = 259,
    DOLLAR = 260,
    PERCENT = 261,
    LBRACKET = 262,
    RBRACKET = 263,
    NEWLINE = 264,
    COMMA = 265,
    QUOTE = 266,
    PLUS = 267,
    MINUS = 268,
    COMMENT = 269,
    REGISTER = 270,
    NUMBER = 271,
    CSR = 272,
    SYMBOL = 273,
    HEX_NUMBER = 274,
    STRING = 275,
    GLOBAL = 276,
    EXTERN = 277,
    SECTION = 278,
    WORD = 279,
    SKIP = 280,
    ASCII = 281,
    EQU = 282,
    END = 283,
    HALT = 284,
    INT = 285,
    IRET = 286,
    CALL = 287,
    RET = 288,
    JMP = 289,
    BEQ = 290,
    BNE = 291,
    BGT = 292,
    PUSH = 293,
    POP = 294,
    XCHG = 295,
    ADD = 296,
    SUB = 297,
    MUL = 298,
    DIV = 299,
    NOT = 300,
    AND = 301,
    OR = 302,
    XOR = 303,
    SHL = 304,
    SHR = 305,
    LD = 306,
    ST = 307,
    CSRRD = 308,
    CSRWR = 309
  };
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 9 "misc/parser.y"

      int num;
      char *str;

#line 117 "parser.tab.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE yylval;

int yyparse (void);

#endif /* !YY_YY_PARSER_TAB_H_INCLUDED  */
