#include "../main_assembler/back_end.h"
#include "../pre_processor/pre_processor.h"

int preProcStage(char *fileArg) {
    char *fileName = NULL;

    fileName = addEnding(fileArg, ".as");
    if (fileName == NULL) {
        fprintf(stderr, "ERROR: Memory allocation for %s.as file name failed.\n", fileArg);
        return CRITICAL_ERROR;
    }

    if (!initialize_key_roots()) {
        fprintf(stderr, "ERROR: Memory allocation for Trie roots failed.\n");
    } else {
        printf("Starting pre-processing stage for file %s.\n", fileName);

        if (process_macro(fileName) == CRITICAL_ERROR) {
            fprintf(stderr, "Error in pre-processing stage of file %s.\n\n", fileName);
            delete_file("output.am");
        } else {
            printf("File %s was successfully pre-processed.\n\n", fileName);
            free(fileName);
            return SUCCESS;
        }
    }

    free(fileName);
    return CRITICAL_ERROR;
}

file_data parseStage(char *fileArg) {
    char *fileName;
    int renameFlag;
    file_data dataStructure = {0};
    dataStructure.errorFlag = SUCCESS;

    fileName = addEnding(fileArg, ".am");
    if (fileName == NULL) {
        fprintf(stderr, "ERROR: Memory allocation for %s.am file name failed.\n", fileArg);
        dataStructure.errorFlag = CRITICAL_ERROR;
    } else {
        renameFlag = rename("output.am", fileName);
        if (renameFlag != SUCCESS) {
            fprintf(stderr, "Error renaming file from 'output.am' to %s.\n", fileName);
            dataStructure.errorFlag = CRITICAL_ERROR;
        }
    }

    if (dataStructure.errorFlag == CRITICAL_ERROR) {
        delete_file("output.am");
    } else {
        dataStructure.symbols.allRoot = createnode();
        if (dataStructure.symbols.allRoot == NULL) {
            dataStructure.errorFlag = CRITICAL_ERROR;
        } else {
            printf("Starting first pass stage for file %s.\n", fileName);

            if (firstPass(fileName, &dataStructure.symbols) == CRITICAL_ERROR) {
                fprintf(stderr, "Error in the first-pass stage of file %s.\n\n", fileName);
                free_symbol_table(&dataStructure.symbols);
                dataStructure.errorFlag = CRITICAL_ERROR;
            } else {
                printf("File %s was successfully processed in the first pass.\n\n", fileName);
                printf("Starting second pass stage for file %s.\n", fileName);

                if (secondPass(fileName, &dataStructure) == CRITICAL_ERROR) {
                    fprintf(stderr, "Error in the second-pass stage of file %s.\n\n", fileName);
                    free_file_data(&dataStructure);
                    dataStructure.errorFlag = CRITICAL_ERROR;
                } else {
                    printf("File %s was successfully processed in the second pass.\n\n", fileName);
                }
            }
        }
    }

    free(fileName);
    return dataStructure;
}

int fileExecutionStage(file_data *dataStructure, char *fileArg) {
    char *fileName, *fileNameOb, *fileNameEnt, *fileNameExt, *symbolType[2] = {"extern", "entry"}, *endings[2] = {".ext", ".ent"};
    int i;

    fileNameOb = addEnding(fileArg, ".ob");
    if (fileNameOb == NULL) {
        fprintf(stderr, "ERROR: Memory allocation for %s.ob file name failed.\n", fileArg);
        return CRITICAL_ERROR;
    }

    printf("Starting code generation stage for %s.as\n\n", fileArg);

    printf("Creating of %s file.\n", fileNameOb);
    if (obExecutionStage(dataStructure, fileNameOb) == CRITICAL_ERROR) {
        fprintf(stderr, "Error in execution of file %s.\n", fileNameOb);
    } else {
        printf("File %s was successfully created.\n\n", fileNameOb);
        for (i = 0; i < 2; i++) {
            if (dataStructure->symbols.importantSym[i].symNames_count == 0) {
                printf("No %s symbols were declared\n", symbolType[i]);
            } else {
                fileName = addEnding(fileArg, endings[i]);
                if (fileName == NULL) {
                    fprintf(stderr, "ERROR: Memory allocation for %s.%s file name failed.\n", fileArg, endings[i]);
                    break;
                }

                printf("Creating of %s file.\n", fileName);
                if (i == extern_sym) {
                    fileNameExt = malloc(strlen(fileName) + 1);
                    if (fileNameExt == NULL) {
                        fprintf(stderr, "ERROR: Memory allocation for %s.ext file name failed.\n", fileArg);
                        break;
                    }
                    strcpy(fileNameExt, fileName);
                    dataStructure->errorFlag = extExecutionStage(dataStructure, fileName);
                } else {
                    fileNameEnt = malloc(strlen(fileName) + 1);
                    if (fileNameEnt == NULL) {
                        fprintf(stderr, "ERROR: Memory allocation for %s.ent file name failed.\n", fileArg);
                        break;
                    }
                    strcpy(fileNameEnt, fileName);
                    dataStructure->errorFlag = entExecutionStage(dataStructure, fileName) == CRITICAL_ERROR;
                }

                if (dataStructure->errorFlag == CRITICAL_ERROR) {
                    fprintf(stderr, "Error in execution of file %s.\n", fileName);
                    break;
                }
                printf("File %s was successfully created.\n\n", fileName);
                free(fileName);
            }
        }
        if (i == 2) {
            printf("\nSuccessfull execution of files for file %s.as\n\n", fileArg);
            if (fileNameOb) free(fileNameOb);
            if (fileNameEnt) free(fileNameEnt);
            if (fileNameExt) free(fileNameExt);
            return SUCCESS;
        }
    }

    if(fileName) free(fileName);
    printf("Deleting executed files for file %s.as if exist\n", fileArg);
    if (fileNameOb) {
        delete_file(fileNameOb);
        free(fileNameOb);
    }
    if (fileNameEnt) {
        delete_file(fileNameEnt);
        free(fileNameEnt);
    }
    if (fileNameExt) {
        delete_file(fileNameExt);
        free(fileNameExt);
    }
    return CRITICAL_ERROR;
}

int obExecutionStage(file_data *dataStructure, char *fileName) {
    int i, j;
    FILE *file;
    char base4Map[4] = {'*', '#', '%', '!'};

    file = fopen(fileName, "w");
    if (file == NULL) {
        fprintf(stderr, "ERROR: Failed to open file %s.\n", fileName);
        return CRITICAL_ERROR;
    }

    fprintf(file, "  %d  %d \n", dataStructure->symbols.IC - IC_START, dataStructure->symbols.DC);

    for (i = 0; i < dataStructure->symbols.IC - IC_START; i++) {
        fprintf(file, "0%d  ", i + IC_START);
        for (j = BASE4_SIZE - 1; j >= 0; j--) {
            fprintf(file, "%c", base4Map[(dataStructure->instrucitonCodes[i] >> (BASE4_SHIFT * j)) & BASE4_MASK]);
        }
        fprintf(file, "\n");
    }

    for (i = 0; i < dataStructure->symbols.DC; i++) {
        fprintf(file, "0%d  ", i + dataStructure->symbols.IC);
        for (j = BASE4_SIZE - 1; j >= 0; j--) {
            fprintf(file, "%c", base4Map[(dataStructure->dataCodes[i] >> (BASE4_SHIFT * j)) & BASE4_MASK]);
        }
        fprintf(file, "\n");
    }

    fclose(file);
    return SUCCESS;
}

int entExecutionStage(file_data *dataStructure, char *fileName) {
    FILE *file;
    int i, tempIndex;

    file = fopen(fileName, "w");
    if (file == NULL) {
        fprintf(stderr, "ERROR: Failed to open file %s.\n", fileName);
        return CRITICAL_ERROR;
    }

    for (i = 0; i < dataStructure->symbols.importantSym[entry_sym].symNames_count; i++) {
        fprintf(file, "%s  ", dataStructure->symbols.importantSym[entry_sym].symNames[i]);
        trie_operation(&dataStructure->symbols.allRoot, dataStructure->symbols.importantSym[entry_sym].symNames[i], &tempIndex, search);
        fprintf(file, "0%d \n", dataStructure->symbols.allSymbols[tempIndex].symbol_options.entry_symbol.address);
    }

    fclose(file);
    return SUCCESS;
}

int extExecutionStage(file_data *dataStructure, char *fileName) {
    FILE *file;
    int i, j, tempIndex;

    file = fopen(fileName, "w");
    if (file == NULL) {
        fprintf(stderr, "ERROR: Failed to open file %s.\n", fileName);
        return CRITICAL_ERROR;
    }

    for (i = 0; i < dataStructure->symbols.importantSym[extern_sym].symNames_count; i++) {
        trie_operation(&dataStructure->symbols.allRoot, dataStructure->symbols.importantSym[extern_sym].symNames[i], &tempIndex, search);
        for (j = 0; j < dataStructure->symbols.allSymbols[tempIndex].symbol_options.extern_symbol.addresses_count; j++) {
            fprintf(file, "%s  ", dataStructure->symbols.importantSym[extern_sym].symNames[i]);
            fprintf(file, "0%d \n", dataStructure->symbols.allSymbols[tempIndex].symbol_options.extern_symbol.addresses[j]);
        }
    }

    fclose(file);
    return SUCCESS;
}

char* addEnding(char* filename, char* ending) {
    char* new_filename = NULL;
    size_t arg_len = strlen(filename), end_len = strlen(ending);

    new_filename = (char *)malloc((arg_len + end_len + 1) * sizeof(char));
    if (new_filename == NULL) {
        return NULL;
    }

    strcpy(new_filename, filename);
    strcat(new_filename, ending);
    return new_filename;
}

void free_symbol_table(symbol_table *symbols) {
    int i, j;
    trie_free(&symbols->allRoot);

    for (i = 0; i < 2; i++) {
        
        for (j = 0; j < symbols->importantSym[i].symNames_count; j++) {
            free(symbols->importantSym[i].symNames[j]);
        }
        free(symbols->importantSym[i].symNames);
    }

    for (i = 0; i < symbols->allSymbols_count; i++) {
        if (symbols->allSymbols[i].symType == extern_sym) {
            free(symbols->allSymbols[i].symbol_options.extern_symbol.addresses);
        }
        free(symbols->allSymbols[i].name);
    }
    free(symbols->allSymbols);
}

void free_file_data(file_data *fileData) {
    free(fileData->dataCodes);
    free(fileData->instrucitonCodes);
    free_symbol_table(&fileData->symbols);
}

void delete_file(char *filename) {
    struct stat buffer;
     if (stat(filename, &buffer) == 0) { /*check if the file exists*/
        if (remove(filename) != 0) { /*delete the file*/
            fprintf(stderr, "Error deleting file.\n");
        }
    }
    return;
}
