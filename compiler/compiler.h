#ifndef __COMPILER_H_
#define __COMPILER_H_

#include "../main_assembler/libraries.h"
#include "../data_structures/trie.h"
#include "../data_structures/syntax_tree.h"

#define ERROR_MEMORY_ALLOC \
    fprintf(stderr, "Error: Memory allocation failed.\n")
#define ERROR_REDEFINE_SYMBOL(file_name, line_number, symbol_name, definition_line) \
fprintf(stderr, "Error in file: %s.\n line %d: symbol %s was defined/declared at line %d and cannot be redefined.\n", file_name, line_number, symbol_name, definition_line);

/*macros for fast access into symbol struct stored data*/
#define INSTRUCTION line_syntax.line_options.instruction
#define EXTERN_SYM dataStructure->symbols.allSymbols[tempIndex].symbol_options.extern_symbol
#define ENTRY_SYM dataStructure->symbols.allSymbols[tempIndex].symbol_options.entry_symbol
#define CONSTANT_SYM dataStructure->symbols.allSymbols[tempIndex].symbol_options.constant_symbol

/*instruction and data code start indices for proper addresses storing*/
#define IC_START 100
#define DC_START 0
#define MAX_RAM_SIZE 4096 /*maximal size of the addresses that can be stored in the RAM during run of one file*/

/*macros for the encoding of the line with bitwise operators*/
#define LABEL_SHIFT 2
#define INSTRUCTION_NUM_SHIFT 2
#define OPCODE_SHIFT 6
#define SOURCE_SHIFT 4
#define DESTINATION_SHIFT 2
#define REG_SOURCE_SHIFT 5
#define REG_DESTINATION_SHIFT 2
#define REG_DISTANCE 3
#define ABSOLUTE 0
#define EXTERNAL 1
#define RELOCATABLE 2
#define MACHINE_CODE_MASK 0x3FFF
#define BASE4_MASK 0x3
#define BASE4_SHIFT 2
#define BASE4_SIZE 7

/**
 * @brief A struct that represents a symbol in our assembly language.
 *
 * This structure is used to track various types of symbols identified during the compilation process,
 * including extern, entry, regular, and constant symbols. It stores details such as the symbol's type,
 * name, declaration line, and specific properties depending on the symbol type, as well as the address reference when the symbol is used.
 *
 * @param symType Enumerated type indicating the symbol's category (extern, entry, regular, constant).
 * @param name character array holding the symbol's name.
 * @param decLine Line number where the symbol is declared.
 * @param symbol_options Union holding additional data specific to the symbol type, structured as follows:
 *        - extern_symbol: holds the addresses of the symbol when it is used.
 *        - constant_symbol: Holds a constant value.
 *        - regular_symbol: Distinguishes between data and code symbols.
 *        - entry_symbol: Holds the address of the defined entry symbol and its type.
 */
typedef struct symbol {
    enum symType { /*enum for the type of the symbol*/
        extern_sym,
        entry_sym,
        regular_sym,
        constant_sym
    } symType;

    char *name; /*name of the symbol*/
    int decLine; /*line where the symbol is declared*/

    union symbol_options { /*union for the different types of the symbols*/

        struct extern_symbol { /*struct for the extern symbol*/
            int *addresses; /*array of addresses where the symbol is used*/
            int addresses_count;
        } extern_symbol;

        struct constant_symbol { /*struct for the constant symbol*/
            int value;
        } constant_symbol;

        struct regular_symbol { /*struct for the regular symbol*/
            enum regularType { 
                data_regular,
                code_regular
            } regularType;
        } regular_symbol;

        struct entry_symbol { /*struct for the entry symbol*/
            int address; /*address of the entry symbol definition*/
            enum entryType { /*enum for the type of the entry symbol*/
                data_entry,
                code_entry,
                not_defined /*entry symbol type in case declared but not defined*/
            } entryType;
        } entry_symbol; 
    } symbol_options;  
} symbol;

/**
 * @brief A struct that represents an important symbol in the assembly language.
 *
 * This structure is used to store the names of important symbols such as extern and entry symbols.
 * It is used to store the names of these symbols for later printing into the .ext and .ent files.
 *
 * @param symNames Array of character pointers holding the names of the important symbols.
 * @param symNames_count Number of important symbols stored in the array.
 */
typedef struct important_symbols {
    char **symNames;
    int symNames_count;
} important_symbols;

/**
 * @brief A struct that represents the symbol table in the assembly language.
 *
 * This structure is used to store and manage symbols detected during the compilation process.
 * It includes a trie structure to store all symbols for fast access to the index and a symbol array to store the symbols with related indices.
 * The symbol table also includes the instruction counter (IC) and data counter (DC) to track the addresses of instructions and data.
 * It also includes a list of important symbols (entry and extern) for later printing into the .ext and .ent files.
 *
 * @param allRoot Pointer to the root of the trie structure holding all symbol names and indices.
 * @param allSymbols Array of symbols detected during the compilation process.
 * @param allSymbols_count Number of symbols stored in the symbol array.
 * @param IC Instruction counter to track the addresses of instructions.
 * @param DC Data counter to track the addresses of data.
 * @param importantSym Array of important symbols (entry and extern) for later printing into the .ext and .ent files.
 */
typedef struct symbol_table {
    trienode *allRoot;
    symbol *allSymbols;
    int allSymbols_count;
    int IC;
    int DC;
    important_symbols importantSym[2];
} symbol_table;

/**
 * @brief Holds the data needed for processing during the second pass of compilation.
 *
 * This structure integrates a symbol table with arrays for instruction code and data code addresses binary value, as well as an error flag
 * to indicate the presence of any errors during the assembly process in the main assembler function.
 *
 * @param symbols Contains the symbol table filled during the first pass, which includes definitions for labels, constants and directives.
 * @param dataCodes array of integers that will store translated to binary machine code data from data directives.
 * @param instrucitonCodes array of integers that will store translated machine code of instructions.
 * @param errorFlag An integer flag to indicate errors during processing stage (0 for no error, 1 for error).
 */
typedef struct file_data {
    symbol_table symbols;
    int *dataCodes;
    int *instrucitonCodes;
    int errorFlag;
} file_data;

/**
 * @brief Performs the first pass over the assembly source code to build the symbol table.
 *
 * This function processes the assembly code file line by line, searching for labels and updating instruction and data counters (IC and DC) for future memory allocation for these addresses.
 * It populates the symbol table with labels, directives, and constants, and resolves their addresses. It also handles
 * the definitions of entry and extern symbols as well as error detection and reporting (for example when the same symbol defined again, when extern symbol defined inside the file etc).
 * Errors encountered are printed directly and are also reflected in the return value with errorFlag. Memory for the symbol table
 * is managed within the function and cleaned up externally at the end of the whole process.
 * @param file_name Name of the file containing assembly code to process.
 * @param symbols Pointer to the symbol_table structure where symbols are stored and managed.
 * @return Returns 0 if the pass completes without errors, otherwise returns 1 indicating an error. crutial for deciding whether to proceed with the second pass or not.
 */
int firstPass(char *file_name, symbol_table *symbols);

/**
 * @brief Initializes and adds a new symbol to the symbol table.
 *
 * Allocates memory for a new symbol and its name, then adds it to the symbol table. This function is called
 * when a new label or symbol is detected.
 * If memory allocation fails at any stage, appropriate error handling is conducted by freeing allocated memory and returning 1 from the first pass function. 
 * 
 * @param symbols Double pointer to the symbol_table structure to which the symbol is added.
 * @param name Name of the symbol to initialize and add.
 */
void initializeSymbol (symbol_table **symbols, char *name);

/**
 * @brief Adds a symbol name to the list of extern and entry symbols for future printing into the .ext and .ent files.
 *
 * Allocates memory for a new entry or extern in the list of important symbols and copies the symbol's name into it.
 * This function is used for later access to the data of the symbols inside the symbol table by searching for their names in the trie structure.
 *
 * @param symbols Double pointer to the symbol_table containing the list of important symbols.
 * @param type The type of the symbol being added (entry, extern).
 * @param index Index of the symbol in the symbol array from symbol table to get its name.
 * @return Returns 0 if the addition is successful, 1 if a memory allocation error occurs.
 */
int initializeImportantSymbolName (symbol_table **symbols, int type, int index);

/**
 * @brief second pass of the assembly compilation, translating arguments into machine code.
 *
 * This function reads through the assembly source file line by line, interprets each line based on syntax and symbol information
 * established in the first pass, and translates it into machine code or data entries. In the end stores the binary value
 * into dataCodes and instructionCodes arrays by IC and DC indices. It resolves symbol addresses and applies
 * necessary adjustments based on symbol types and usage contexts. In addition, 
 * reports errors for undefined symbols that does not exist in the symbol table.
 * If found constant label that was used as regular label operand and not as a number or array index, reports an error.
 *
 * @param file_name The name of the file being compiled.
 * @param dataStructure Pointer to the file_data structure which holds necessary data for final translation into 4 BASE code.
 * @return Returns 0 if successful without errors, 1 if any errors were encountered during processing.
 */
int secondPass(char *file_name, file_data *DataStructure);

/**
 * @brief Encodes an assembly instruction into machine code format based on defined operation types and operands.
 *
 * This function translates parsed assembly instruction components into a single integer representing the machine code,
 * applying shifts and masks as defined by the 14-bit machine architecture.
 *
 * @param line_syntax Parsed syntax of the line containing the instruction.
 * @param dataStructure Pointer to the file_data structure which provides storage for symbols and code.
 * @return The encoded instruction as an integer.
 */
int encodeInstruction(syntax line_syntax, file_data *dataStructure);

/**
 * @brief Allocates memory to store the address of an external symbol usage.
 *
 * This function manages the array of addresses where an external symbol is referenced, expanding the array as needed by reallocation.
 *
 * @param externSymbol Pointer to the extern_symbol structure where addresses are stored.
 * @param address The code image value where the external symbol is referenced.
 * @return Returns 0 on successful allocation, 1 on memory allocation failure.
 */
int allocateExternalAddress(struct extern_symbol *externSymbol, int address);

/**
 * @brief Resolves labels into addresses or external references during the second pass.
 *
 * Depending on the symbol type (regular, external, entry), this function adjusts the instruction code to include
 * the appropriate address or marker. For external symbols, 
 * it also manages the recording of external references with the function allocateExternalAddress.
 *
 * @param dataStructure Pointer to the file_data structure holding all compilation data.
 * @param tempIndex Index of the symbol in the symbol table.
 * @param IC The current instruction counter, used for address calculations and storing machine code.
 * @return Returns 0 if the label was successfully analyzed, 1 if an error occurred that should stop compilation.
 * 
 * @note the constant symbols are not resolved in this function, as they are already resolved in the secondPass function.
 */
int analyzeLabel(file_data *dataStructure, int tempIndex, int IC);

#endif /*__COMPILER_H_*/