# Compiler and compiler flags
CC = gcc
CFLAGS = -ansi -pedantic -Wall
PROG_NAME = assembler
DEBUG = -g

.PHONY: clean

# Directories
COMPILER_DIR = compiler
DATA_STRUCT_DIR = data_structures
MAIN_ASSEMBLER_DIR = main_assembler
PRE_PROCESSOR_DIR = pre_processor

# Source files with paths
SRCS = $(MAIN_ASSEMBLER_DIR)/assembler.c $(MAIN_ASSEMBLER_DIR)/back_end.c \
       $(COMPILER_DIR)/first_pass.c $(COMPILER_DIR)/second_pass.c \
       $(DATA_STRUCT_DIR)/syntax_tree.c $(DATA_STRUCT_DIR)/trie.c \
       $(PRE_PROCESSOR_DIR)/pre_processor.c

# Object files
OBJS = $(SRCS:.c=.o)

# Linking the executable
$(PROG_NAME): $(OBJS)
	$(CC) $(CFLAGS) $(DEBUG) $^ -o $@

# Compiling source files into object files
$(MAIN_ASSEMBLER_DIR)/assembler.o: $(MAIN_ASSEMBLER_DIR)/assembler.c $(MAIN_ASSEMBLER_DIR)/back_end.h $(PRE_PROCESSOR_DIR)/pre_processor.h

$(MAIN_ASSEMBLER_DIR)/back_end.o: $(MAIN_ASSEMBLER_DIR)/back_end.c $(MAIN_ASSEMBLER_DIR)/back_end.h $(PRE_PROCESSOR_DIR)/pre_processor.h $(COMPILER_DIR)/compiler.h

$(COMPILER_DIR)/first_pass.o: $(COMPILER_DIR)/first_pass.c $(COMPILER_DIR)/compiler.h

$(PRE_PROCESSOR_DIR)/pre_processor.o: $(PRE_PROCESSOR_DIR)/pre_processor.c $(PRE_PROCESSOR_DIR)/pre_processor.h $(MAIN_ASSEMBLER_DIR)/libraries.h $(DATA_STRUCT_DIR)/trie.h

$(COMPILER_DIR)/second_pass.o: $(COMPILER_DIR)/second_pass.c $(COMPILER_DIR)/compiler.h

$(DATA_STRUCT_DIR)/syntax_tree.o: $(DATA_STRUCT_DIR)/syntax_tree.c $(MAIN_ASSEMBLER_DIR)/libraries.h $(DATA_STRUCT_DIR)/trie.h $(DATA_STRUCT_DIR)/syntax_tree.h

$(DATA_STRUCT_DIR)/trie.o: $(DATA_STRUCT_DIR)/trie.c $(DATA_STRUCT_DIR)/trie.h $(MAIN_ASSEMBLER_DIR)/libraries.h

%.o:
	$(CC) -c $(CFLAGS) $(DEBUG) $< -o $@

clean:
	rm -f $(OBJS) *.ob *.ext *.ent *.am
	rm -f tests/*.ob tests/*.ext tests/*.ent tests/*.am