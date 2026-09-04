
ASSEMBLER_FILES = $(wildcard src/assembler/*.cpp)
LINKER_FILES = \
$(wildcard src/linker/*.cpp) \
src/assembler/section.cpp \
src/assembler/symbol_table.cpp 


EMULATOR_FILES = $(wildcard src/emulator/*.cpp)

ASSEMBLER_NAME = bin/assembler
LINKER_NAME = bin/linker
EMULATOR_NAME = bin/emulator

ASSEMBLER_ESSENTIALS = inc/assembler

BIN_FILES = \
$(ASSEMBLER_NAME) \
$(LINKER_NAME) \
$(EMULATOR_NAME) \

PARSER_FILES = \
$(PARSER_DEST_C) \
$(PARSER_DEST_H)

LEXER_FILES = \
$(LEXER_DEST)

PARSER_SRC = misc/parser.y
LEXER_SRC = misc/lexer.l
PARSER_DEST_C = parser.tab.c
PARSER_DEST_H = parser.tab.h
LEXER_DEST = lex.yy.c


all: bin $(ASSEMBLER_NAME) $(LINKER_NAME) $(EMULATOR_NAME)

bin:
	mkdir -p bin

$(PARSER_DEST_C) $(PARSER_DEST_H): $(PARSER_SRC)
	bison -d $(PARSER_SRC)

$(LEXER_DEST): $(PARSER_DEST_C) $(PARSER_DEST_H) $(LEXER_SRC)
	flex $(LEXER_SRC)

$(ASSEMBLER_NAME): $(ASSEMBLER_FILES) $(PARSER_DEST_H) $(PARSER_DEST_C) $(LEXER_DEST)
	g++ -I$(ASSEMBLER_ESSENTIALS) $(ASSEMBLER_FILES) $(PARSER_DEST_C) $(LEXER_DEST) -o $@ -lfl

$(LINKER_NAME): $(LINKER_FILES)
	g++ -Iinc/linker -o $@ $^

$(EMULATOR_NAME): $(EMULATOR_FILES)
	g++ -Iinc/emulator -Iinc/linker -o $@ $^

clean:
	rm -f $(BIN_FILES) $(PARSER_FILES) $(LEXER_FILES)


