#include "../compiler/compiler.h"

int secondPass (char *file_name, file_data *dataStructure) {
    char line[MAX_LINE_LENGTH];
    int line_number = 1, errorFlag = 0, i, tempIndex;
    syntax line_syntax = {0};
    int IC, DC;

    FILE *file = fopen(file_name, "r");
    if (file == NULL) {
        printf("Error: File not found.\n");
        return CRITICAL_ERROR;
    }

    IC = dataStructure->symbols.IC - IC_START; /* set the indices for instruction and data codes */
    DC = dataStructure->symbols.DC;

    if (IC + DC > MAX_RAM_SIZE) { /* check if the amount of codes bigger than the RAM size */
        fprintf(stderr, "Error: Program is too large.\n");
        return CRITICAL_ERROR;
    }

    dataStructure->instrucitonCodes = malloc(IC * sizeof(int)); /* allocate memory for instruction and data codes */
    dataStructure->dataCodes = malloc(DC * sizeof(int));

    if (dataStructure->instrucitonCodes == NULL || dataStructure->dataCodes == NULL) {
        ERROR_MEMORY_ALLOC;
        if (dataStructure->instrucitonCodes != NULL) free(dataStructure->instrucitonCodes);
        if (dataStructure->dataCodes != NULL) free(dataStructure->dataCodes);
        return CRITICAL_ERROR;
    }
    memset(dataStructure->instrucitonCodes, 0, IC * sizeof(int)); /* set the memory to 0 */
    memset(dataStructure->dataCodes, 0, DC * sizeof(int));


    IC = 0; /* reset the indices */
    DC = 0;
    while (fgets(line, MAX_LINE_LENGTH, file) != NULL) {
        line_syntax = parse_line(line); /* parse the line */
        if (line_syntax.line_type == instruction_line) { /* check if the line is an instruction */

            dataStructure->instrucitonCodes[IC] = encodeInstruction(line_syntax, dataStructure); /* encode the instruction */
            IC++;
            if (INSTRUCTION.operands[0].operand_type == register_op && INSTRUCTION.operands[1].operand_type == register_op) { /*if the operands are 2 registers, encode into one binary code*/
                dataStructure->instrucitonCodes[IC] = INSTRUCTION.operands[0].operand_options.register_operand << REG_SOURCE_SHIFT;
                dataStructure->instrucitonCodes[IC] |= INSTRUCTION.operands[1].operand_options.register_operand << REG_DESTINATION_SHIFT;
                dataStructure->instrucitonCodes[IC] &= MACHINE_CODE_MASK;
                IC++;
            } else { /* if the operands are not 2 registers, encode each separately */
                for (i = 0; i < 2; i++) {

                    if (INSTRUCTION.operands[i].operand_type == empty_op) break; /* if there are no more operands, break */

                    switch (INSTRUCTION.operands[i].operand_type) { /* encode the operand by its type*/
                        case number_op:
                            dataStructure->instrucitonCodes[IC] = INSTRUCTION.operands[i].operand_options.number_operand << INSTRUCTION_NUM_SHIFT;
                            break;
                        case label_op:
                            if (trie_operation(&dataStructure->symbols.allRoot, INSTRUCTION.operands[i].operand_options.label_operand, &tempIndex, search)) { /* search for the label in the trie of symbols */
                                if (dataStructure->symbols.allSymbols[tempIndex].symType == constant_sym) { /* check if the label is a constant */
                                    if (line_syntax.line_options.instruction.operands[i].constantFlag == 1) { /* check if the constant is used legal */
                                        dataStructure->instrucitonCodes[IC] = CONSTANT_SYM.value << INSTRUCTION_NUM_SHIFT;
                                        dataStructure->instrucitonCodes[IC] |= ABSOLUTE;
                                    } else { /* if the constant is used illegal, print an error */
                                        fprintf(stderr, "Error in file: %s: line %d: illegal use of constant number %s as label.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.label_operand);
                                        errorFlag = 1;
                                    }
                                } else if (analyzeLabel(dataStructure, tempIndex, IC) == 1) return CRITICAL_ERROR; /*encode the label address if not a constant. In case of memory error for external addresses return 1*/ 
                            } else { /* if the label is not found, print an error */
                                fprintf(stderr, "Error in file: %s: line %d: undefined symbol %s.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.label_operand);
                                errorFlag = 1;
                            }
                            break;
                        case array_op:
                            if (trie_operation(&dataStructure->symbols.allRoot, INSTRUCTION.operands[i].operand_options.array_operand.array_label, &tempIndex, search)) { /* search for the array label in the trie of symbols */
                                if (dataStructure->symbols.allSymbols[tempIndex].symType == constant_sym) { /* check if the label is a constant */
                                    fprintf(stderr, "Error in file: %s: line %d: cannot use constant %s as array label.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.array_operand.array_label);
                                    errorFlag = 1;
                                } else if (analyzeLabel(dataStructure, tempIndex, IC) == 1) return CRITICAL_ERROR; /*encode the label address if not a constant. In case of memory error for external addresses return 1*/
                                dataStructure->instrucitonCodes[IC] &= MACHINE_CODE_MASK;
                            } else { /* if the label is not found, print an error */
                                fprintf(stderr, "Error in file: %s: line %d: undefined symbol %s.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.array_operand.array_label);
                                errorFlag = 1;
                            }
                            IC++;
                            if (INSTRUCTION.operands[i].operand_options.array_operand.array_type == array_label) { /* check if the array index is a label */
                                if (trie_operation(&dataStructure->symbols.allRoot, INSTRUCTION.operands[i].operand_options.array_operand.index_type.label_index, &tempIndex, search)) {
                                    if (dataStructure->symbols.allSymbols[tempIndex].symType != constant_sym) { /* check if the label is not a constant, it is illegal */
                                        fprintf(stderr, "Error in file: %s: line %d: array index %s must be a constant.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.array_operand.index_type.label_index);
                                        errorFlag = 1;
                                    } else { /* if the label is a constant, encode it */
                                        dataStructure->instrucitonCodes[IC] = CONSTANT_SYM.value << LABEL_SHIFT;
                                        dataStructure->instrucitonCodes[IC] |= ABSOLUTE;
                                    }
                                } else { /* if the label is not found, print an error */
                                    fprintf(stderr, "Error in file: %s: line %d: undefined symbol %s.\n", file_name, line_number, INSTRUCTION.operands[i].operand_options.array_operand.index_type.label_index);
                                    errorFlag = 1;
                                }
                            } else { /* if the array index is a number, encode it */
                                dataStructure->instrucitonCodes[IC] = INSTRUCTION.operands[i].operand_options.array_operand.index_type.number_index << INSTRUCTION_NUM_SHIFT;
                                dataStructure->instrucitonCodes[IC] |= ABSOLUTE;
                            }
                            break;
                        case register_op:
                            dataStructure->instrucitonCodes[IC] = INSTRUCTION.operands[i].operand_options.register_operand << (REG_SOURCE_SHIFT - (i * REG_DISTANCE)); /* encode the register */
                            break;
                        default:
                            break;
                    }
                    dataStructure->instrucitonCodes[IC] &= MACHINE_CODE_MASK; /* mask the machine code at the end*/
                    IC++;
                }
            }
        } else if (line_syntax.line_type == directive_line) { /* check if the line is a directive */
            if (line_syntax.line_options.directive.direction_type == data_direct) { /* check if the directive is data */
                for (i = 0; i < line_syntax.line_options.directive.direction_options.data_array.dataCount; i++) { /* encode the data arguments */
                    if (line_syntax.line_options.directive.direction_options.data_array.data[i].data_type == def_label_data) { /* check if the data is a label */
                        if (trie_operation(&dataStructure->symbols.allRoot, line_syntax.line_options.directive.direction_options.data_array.data[i].data_options.def_label, &tempIndex, search)) { /* search for the label in the trie of symbols */
                            if (dataStructure->symbols.allSymbols[tempIndex].symType != constant_sym) {  /* check if the label is not a constant */
                                fprintf(stderr, "Error in file: %s: line %d: cannot use not a constant label %s as data.\n", file_name, line_number, line_syntax.line_options.directive.direction_options.data_array.data[i].data_options.def_label);
                                errorFlag = 1;
                            } else { /* if the label is a constant, encode it */
                                dataStructure->dataCodes[DC] |= CONSTANT_SYM.value;
                            }
                        } else { /* if the label is not found, print an error */
                            fprintf(stderr, "Error in file: %s: line %d: undefined symbol %s.\n", file_name, line_number, line_syntax.line_options.directive.direction_options.data_array.data[i].data_options.def_label);
                            errorFlag = 1;
                        }
                    } else { /* if the data is a number, encode it */
                        dataStructure->dataCodes[DC] |= line_syntax.line_options.directive.direction_options.data_array.data[i].data_options.number;
                    }
                    dataStructure->dataCodes[DC] &= MACHINE_CODE_MASK;
                    DC++;
                }
                
            } else if (line_syntax.line_options.directive.direction_type == string_direct) { /* check if the directive is string */
                for (i = 0; i < strlen(line_syntax.line_options.directive.direction_options.string); i++) { /* encode each letter by its ASCII value */
                    dataStructure->dataCodes[DC] |= line_syntax.line_options.directive.direction_options.string[i];
                    dataStructure->dataCodes[DC] &= MACHINE_CODE_MASK;
                    DC++;
                }
                dataStructure->dataCodes[DC] &= MACHINE_CODE_MASK;
                DC++;
            }
        }
        line_number++; /* increase the line number */
        free_syntax(&line_syntax); /* free the syntax structure in the end*/
    }
    return errorFlag; /* return the error flag. if 0 success, if 1 there was an error */
}

int encodeInstruction(syntax line_syntax, file_data *dataStructure) {
    int machineCode = 0, i, tempIndex;
    machineCode = INSTRUCTION.instruction_type << OPCODE_SHIFT; /* encode the opcode type */
    
    for (i = 0; i < 2; i++) { 
        if (line_syntax.line_options.instruction.operands[i].operand_type == label_op) { /* check if the operand is a label */
            if (trie_operation(&dataStructure->symbols.allRoot, line_syntax.line_options.instruction.operands[i].operand_options.label_operand, &tempIndex, search)) { /* search for the label in the trie of symbols */
                if (dataStructure->symbols.allSymbols[tempIndex].symType == constant_sym) { /* check if the label is a constant */
                    INSTRUCTION.operands[i].operand_type = number_op; /*temporary change the operand type to number for valid encoding*/
                }
            }
        }
    }

    if (INSTRUCTION.operands[0].operand_type != empty_op) { 
        if (INSTRUCTION.operands[1].operand_type == empty_op) { /* if there is one operand, put as destination operand*/
            machineCode |= INSTRUCTION.operands[0].operand_type << DESTINATION_SHIFT; 
        } else {
            machineCode |= INSTRUCTION.operands[0].operand_type << SOURCE_SHIFT;
        }
    } 
    
    if (INSTRUCTION.operands[1].operand_type != empty_op) { /*additional check for second operand, avoiding overriding the destination operand*/
        machineCode |= INSTRUCTION.operands[1].operand_type << DESTINATION_SHIFT;
    }

    machineCode &= MACHINE_CODE_MASK;
    return machineCode;
}

int allocateExternalAddress(struct extern_symbol *externSymbol, int address) {
    int *temp_addresses;

    if (externSymbol->addresses_count == 0) { /*if current extern symbol was not used before*/
        temp_addresses = (int *) malloc(sizeof(int)); 
        
    } else { /*if current extern symbol was used before, allocate memory for additional address*/
        temp_addresses = (int *) realloc(externSymbol->addresses, (externSymbol->addresses_count + 1) * sizeof(int));
    }

    if (temp_addresses == NULL) {
        ERROR_MEMORY_ALLOC;
        return CRITICAL_ERROR;
    }
    externSymbol->addresses = temp_addresses; /*update the addresses array*/     
    externSymbol->addresses[externSymbol->addresses_count] = address;
    externSymbol->addresses_count++;
    return SUCCESS;
}

int analyzeLabel(file_data *dataStructure, int tempIndex, int IC) {
    switch (dataStructure->symbols.allSymbols[tempIndex].symType) { /* encode the label by its type */
        case regular_sym: /* if the label is regular, encode it */
            dataStructure->instrucitonCodes[IC] = dataStructure->symbols.allSymbols[tempIndex].decLine << LABEL_SHIFT;
            dataStructure->instrucitonCodes[IC] |= RELOCATABLE;
            break;
        case extern_sym: /* if the label is external, encode it and add the address where the external symbol appears */
            dataStructure->instrucitonCodes[IC] |= EXTERNAL;
            if (allocateExternalAddress(&EXTERN_SYM, IC + IC_START)) return CRITICAL_ERROR; /*if allocation got error return 1*/
            break;
        case entry_sym: /* if the label is entry, encode it */
            dataStructure->instrucitonCodes[IC] = ENTRY_SYM.address << LABEL_SHIFT;
            dataStructure->instrucitonCodes[IC] |= RELOCATABLE;
            break;
        default:
            break;
    }
    return SUCCESS;
}
