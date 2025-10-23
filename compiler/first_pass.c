#include "../compiler/compiler.h"

int firstPass(char *file_name, symbol_table *symbols) {
    char line[MAX_LINE_LENGTH];
    int line_number = 1, errorFlag = 0, IC = IC_START, DC = DC_START, tempIndex, i;
    syntax line_syntax = {0};
    FILE *file;

    file = fopen(file_name, "r");
    if (file == NULL) {
        printf("Error: File not found.\n");
        return 1;
    }
    while (fgets(line, MAX_LINE_LENGTH, file) != NULL) {

        line_syntax = parse_line(line); /* Parse the line */
        if (line_syntax.syntax_error[0] != '\0') { /* Check if there was a syntax error */
            printf("Error in file: %s: line %d: %s",file_name, line_number, line_syntax.syntax_error);
            line_number++;
            errorFlag = 1;
            continue;
        } else if (line_syntax.line_type == empty_line) { /* Check if the line is empty */
            line_number++;
            continue;
        }

        if (line_syntax.label != NULL && line_syntax.label[0] != '\0') { /* Check if there is a label */
            if (trie_operation(&symbols->allRoot, line_syntax.label, &tempIndex, search)) { /* Check if the label was already defined */
                if (symbols->allSymbols[tempIndex].symType == entry_sym) { /* Check if the label was declared as entry */
                    if (symbols->allSymbols[tempIndex].symbol_options.entry_symbol.entryType != not_defined) { /* Check if the entry was already defined */
                        ERROR_REDEFINE_SYMBOL(file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].symbol_options.entry_symbol.address);
                        errorFlag = 1;
                    } else { /* If the entry was not defined, define it now*/
                        if (line_syntax.line_type == directive_line) {
                            symbols->allSymbols[tempIndex].symbol_options.entry_symbol.address = DC;
                            symbols->allSymbols[tempIndex].symbol_options.entry_symbol.entryType = data_entry;
                        } else {
                            symbols->allSymbols[tempIndex].symbol_options.entry_symbol.address = IC;
                            symbols->allSymbols[tempIndex].symbol_options.entry_symbol.entryType = code_entry;
                        }
                    }
                } else { /* If the label was not declared as entry, it was already defined as regular symbol*/
                    ERROR_REDEFINE_SYMBOL(file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                    errorFlag = 1;
                } 
            } else { /* If the label was not defined, define it now */
                initializeSymbol(&symbols, line_syntax.label);
                if (symbols->allSymbols == NULL) {
                    free_syntax(&line_syntax);
                    return CRITICAL_ERROR;
                }
                tempIndex = symbols->allSymbols_count - 1;
                trie_operation(&symbols->allRoot, line_syntax.label, &tempIndex, insert); /* Insert the label to the trie */

                if (line_syntax.line_type == directive_line) {
                    symbols->allSymbols[symbols->allSymbols_count - 1].decLine = DC;
                    symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.regular_symbol.regularType = data_regular;
                } else {
                    symbols->allSymbols[symbols->allSymbols_count - 1].decLine = IC;
                    symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.regular_symbol.regularType = code_regular;
                }
                symbols->allSymbols[symbols->allSymbols_count - 1].symType = regular_sym;
            }
        } else if (line_syntax.line_type == const_def_line) { /* Check if the line is a constant definition */
            if (trie_operation(&symbols->allRoot, line_syntax.line_options.const_def.definition, &tempIndex, search)) { /* Check if the constant was already defined */
                ERROR_REDEFINE_SYMBOL(file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                errorFlag = 1;
            } else { /* If the constant was not defined, define it now */
                initializeSymbol(&symbols, line_syntax.line_options.const_def.definition);
                if (symbols->allSymbols == NULL) {
                    free_syntax(&line_syntax);
                    return CRITICAL_ERROR;
                }
                symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.constant_symbol.value = line_syntax.line_options.const_def.number;
                symbols->allSymbols[symbols->allSymbols_count - 1].decLine = line_number;
                symbols->allSymbols[symbols->allSymbols_count - 1].symType = constant_sym;
                tempIndex = symbols->allSymbols_count - 1;
                trie_operation(&symbols->allRoot, line_syntax.line_options.const_def.definition, &tempIndex, insert); /* Insert the constant to the trie */
            }
        } else if (line_syntax.line_type == directive_line && line_syntax.line_options.directive.direction_type == external_direct) { /* Check if the line is an external directive */
            if (trie_operation(&symbols->allRoot, line_syntax.line_options.directive.direction_options.ent_or_ext_label, &tempIndex, search)) { /* Check if the external symbol was declared*/
                if (symbols->allSymbols[tempIndex].symType != extern_sym) { /* Check if the symbol was declared as non external */
                    ERROR_REDEFINE_SYMBOL(file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                    errorFlag = 1;
                } else { /* If the symbol was already declared as external, print a warning */
                    printf("Warning in file: %s: line %d: symbol %s was already declared at line %d.\n", file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                }
            } else { /* If the extern symbol was not declared, declare it now */
                initializeSymbol(&symbols, line_syntax.line_options.directive.direction_options.ent_or_ext_label);
                if (symbols->allSymbols == NULL) {
                    free_syntax(&line_syntax);
                    return CRITICAL_ERROR;
                }
                symbols->allSymbols[symbols->allSymbols_count - 1].decLine = line_number;
                symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.extern_symbol.addresses = NULL;
                symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.extern_symbol.addresses_count = 0;
                symbols->allSymbols[symbols->allSymbols_count - 1].symType = extern_sym;
                tempIndex = symbols->allSymbols_count - 1;
                trie_operation(&symbols->allRoot, line_syntax.line_options.directive.direction_options.ent_or_ext_label, &tempIndex, insert); /* Insert the symbol to the trie */
            }
        } else if (line_syntax.line_type == directive_line && line_syntax.line_options.directive.direction_type == entry_direct) { /* Check if the line is an entry directive */
            if (trie_operation(&symbols->allRoot, line_syntax.line_options.directive.direction_options.ent_or_ext_label, &tempIndex, search)) { /* Check if the entry symbol was declared */
                if (symbols->allSymbols[tempIndex].symType == extern_sym || symbols->allSymbols[tempIndex].symType == constant_sym) { /* Check if the symbol was declared as external or constant */
                    ERROR_REDEFINE_SYMBOL(file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                    errorFlag = 1;
                } else if (symbols->allSymbols[tempIndex].symType == entry_sym){ /* Check if the symbol was already declared as entry */
                    printf("Warning in file: %s: line %d: symbol %s was already declared at line %d.\n", file_name, line_number, symbols->allSymbols[tempIndex].name, symbols->allSymbols[tempIndex].decLine);
                } else { /* If the symbol was not declared as entry but exist as a regular, declare it now as an entry */
                    symbols->allSymbols[tempIndex].symbol_options.entry_symbol.entryType = symbols->allSymbols[tempIndex].symbol_options.regular_symbol.regularType;
                    symbols->allSymbols[tempIndex].symbol_options.entry_symbol.address = symbols->allSymbols[tempIndex].decLine;
                    symbols->allSymbols[tempIndex].symType = entry_sym;
                    symbols->allSymbols[tempIndex].decLine = line_number;
                }
            } else {  /* If the entry symbol was not declared at all, declare it now */
                initializeSymbol(&symbols, line_syntax.line_options.directive.direction_options.ent_or_ext_label);
                if (symbols->allSymbols == NULL) {
                    free_syntax(&line_syntax);
                    return CRITICAL_ERROR;
                }
                symbols->allSymbols[symbols->allSymbols_count - 1].decLine = line_number;
                symbols->allSymbols[symbols->allSymbols_count - 1].symbol_options.entry_symbol.entryType = not_defined;
                symbols->allSymbols[symbols->allSymbols_count - 1].symType = entry_sym;
                tempIndex = symbols->allSymbols_count - 1;
                trie_operation(&symbols->allRoot, line_syntax.line_options.directive.direction_options.ent_or_ext_label, &tempIndex, insert); /* Insert the symbol to the trie */
            }
        }

        if (line_syntax.line_type == instruction_line) { /* Check if the line is an instruction, count the amount of instruction addresses*/
            IC++;
            if (line_syntax.line_options.instruction.operands[0].operand_type == register_op && line_syntax.line_options.instruction.operands[1].operand_type == register_op) { /* If the operands are 2 registers, count only one address */
                IC++;
            } else { /* If the operands are not 2 registers, count address for each non empty operand */
                for (i = 0; i < 2; i++) {
                    if (line_syntax.line_options.instruction.operands[i].operand_type == empty_op) {
                        break;
                    } else if (line_syntax.line_options.instruction.operands[i].operand_type == array_op) {
                        IC += 2;
                    } else {
                        IC++;
                    }
                }
            }
        } else if (line_syntax.line_type == directive_line && line_syntax.line_options.directive.direction_type == data_direct) { /* Check if the line is a data directive, count the amount of data addresses */
            DC += line_syntax.line_options.directive.direction_options.data_array.dataCount;
        } else if (line_syntax.line_type == directive_line && line_syntax.line_options.directive.direction_type == string_direct) { /* Check if the line is a string directive, count the amount of string addresses for each letter */
            DC += strlen(line_syntax.line_options.directive.direction_options.string) + 1;
        }
        line_number++;
        symbols->IC = IC; /* Update the IC and DC in the symbol table */
        symbols->DC = DC;
        free_syntax(&line_syntax); /* Free the syntax struct in the end*/
    }

    for (i = 0; i < symbols->allSymbols_count; i++) { /*loop to access each symbol that we declared*/
        if (symbols->allSymbols[i].symType == entry_sym) { /* Check if the symbol is an entry */
            if (symbols->allSymbols[i].symbol_options.entry_symbol.entryType == not_defined) { /* Check if the entry was defined */
                fprintf(stderr, "Error in file: %s: symbol %s was declared at line %d as entry but was not defined.\n", file_name, symbols->allSymbols[i].name, symbols->allSymbols[i].decLine);
                errorFlag = 1;
            } else { /* If the entry was defined and it is a directive line, adjust the address to be sorted after the last IC */
                if (symbols->allSymbols[i].symbol_options.entry_symbol.entryType == data_entry) {
                symbols->allSymbols[i].symbol_options.entry_symbol.address += IC;
                }
                if (initializeImportantSymbolName(&symbols, entry_sym, i)) return CRITICAL_ERROR; /* Initialize the important symbol name for later access and printing into .ent file*/
            } 

        } else if (symbols->allSymbols[i].symType == regular_sym && symbols->allSymbols[i].symbol_options.regular_symbol.regularType == data_regular){ /* If the symbol is a regular symbol and it is a data regular, adjust the address to be sorted after the last IC */
            symbols->allSymbols[i].decLine += IC;
        } else if (symbols->allSymbols[i].symType == extern_sym) { /* If the symbol is an external symbol, initialize the important symbol name for later access and printing into .ext file */
            if (initializeImportantSymbolName(&symbols, extern_sym, i)) return CRITICAL_ERROR;
        }
    }

    return errorFlag;
}

void initializeSymbol(symbol_table **symbols, char *name) {
    symbol *tempArray;
    int nameLength;

    if ((*symbols)->allSymbols_count == 0) { /* Check if the symbol table is empty */
        tempArray = (symbol *)malloc(sizeof(symbol));
    } else { /* If the symbol table is not empty, reallocate the memory */
        tempArray = (symbol *)realloc((*symbols)->allSymbols, sizeof(symbol) * ((*symbols)->allSymbols_count + 1));
    }

    if (tempArray == NULL) {
        ERROR_MEMORY_ALLOC;
        return;
    }

    (*symbols)->allSymbols = tempArray; /* Update the symbol table address*/
    nameLength = strlen(name);
    (*symbols)->allSymbols[(*symbols)->allSymbols_count].name = (char *)malloc((nameLength + 1) * sizeof(char)); /* Allocate memory for the symbol name */

    if ((*symbols)->allSymbols[(*symbols)->allSymbols_count].name == NULL) {
        ERROR_MEMORY_ALLOC;
        if ((*symbols)->allSymbols_count == 0) {
            free(tempArray);
        }
        return;
    }

    strcpy((*symbols)->allSymbols[(*symbols)->allSymbols_count].name, name); /* Copy the name to the symbol table */
    (*symbols)->allSymbols_count++;
}

int initializeImportantSymbolName (symbol_table **symbols, int type, int index) {
    char **tempArray;
    int nameLength;

    if ((*symbols)->importantSym[type].symNames_count == 0) { /* Check if the important symbol table is empty */
        tempArray = (char **)malloc(sizeof(char *));
    } else { /* If the important symbol table is not empty, reallocate the memory */
        tempArray = (char **)realloc((*symbols)->importantSym[type].symNames, sizeof(char *) * ((*symbols)->importantSym[type].symNames_count + 1));
    }

    if (tempArray == NULL) {
        ERROR_MEMORY_ALLOC;
        return CRITICAL_ERROR;
    }

    (*symbols)->importantSym[type].symNames = tempArray; /* Update the important symbol table address */
    nameLength = strlen((*symbols)->allSymbols[index].name); 
    (*symbols)->importantSym[type].symNames[(*symbols)->importantSym[type].symNames_count] = (char *)malloc((nameLength + 1) * sizeof(char)); /* Allocate memory for the important symbol name */

    if ((*symbols)->importantSym[type].symNames[(*symbols)->importantSym[type].symNames_count] == NULL) {
        ERROR_MEMORY_ALLOC;
        if ((*symbols)->importantSym[type].symNames_count == 0) {
            free(tempArray);
        }
        return CRITICAL_ERROR;
    }

    strcpy((*symbols)->importantSym[type].symNames[(*symbols)->importantSym[type].symNames_count], (*symbols)->allSymbols[index].name); /* Copy the name to the important symbol table */
    (*symbols)->importantSym[type].symNames_count++; /* Update the important symbol table count */
    return SUCCESS;
}
