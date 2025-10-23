#include "../main_assembler/libraries.h"
#include "../data_structures/trie.h"
#include "../pre_processor/pre_processor.h"

int process_macro(char *filename) {
    /*initialize important variables*/
    FILE *file_in, *file_out; 
    int criticalError = 0, lineCount = 0, macroCount = 0, macroLine, i = 0;
    char line[MAX_LINE_LENGTH], *word = NULL;
    long originalPos = 0, startPos = -1, endPos = -1;
    macro *macroList = NULL; /* list of macros to store the start and end position of each macro*/

    file_in = fopen(filename, "r");
    file_out = fopen("output.am", "w");

    if (file_in == NULL || file_out == NULL) { /*check if files are opened correctly*/
        fprintf(stderr, "error opening files.\n");
        if (file_in) fclose(file_in);
        if (file_out) fclose(file_out);
        return CRITICAL_ERROR;
    }

    while (fgets(line, MAX_LINE_LENGTH, file_in)) { /*read line by line from the input file*/
        for (i = 0; i < strlen(line); i++) {
            if (isspace(line[i])) {
                continue;
            }
            break;
        }
        if (line[i] == ';' || line[i] == '\n') { /*skip comments and empty lines*/
            check_length(file_in, line);
            lineCount++;
            continue;
        }

        lineCount++;
        if (check_length(file_in, line)) { /*check if line is longer than 80 characters and skip them so next scan from a file will be a new line*/
            fprintf(stderr, "ERROR: at line %d - line can not be longer than 80 characters. The program will process only the first 80 characters.\n", lineCount);
            line[MAX_LINE_LENGTH - 1] = '\0'; /*replace the last character of the line with a new line character*/
        }

        word = strtok(line, " \t\n"); /*get the first word from the line*/
        if (word == NULL) { /*skip lines that have only white chars*/
            continue;
        }

        if (strcmp(word, "mcr") == 0) { /*if the line is a macro definition*/

            word = strtok(NULL, " \t\n"); /*get the macro name*/
            macroLine = lineCount; /*store the line number where current macro was defined*/

            if (validate_macro(word, lineCount, &macroList) == CRITICAL_ERROR) { /*check if the macro name is legal*/
                go_to_endmcr(file_in, &lineCount); /* if macro name is illegal, after each mcr comes endmcr at the end*/
                criticalError = CRITICAL_ERROR;                        /*skip to the end of the macro definition without saving illegal macro definition*/
                continue; /*skip to the next line*/
            }

            startPos = ftell(file_in); /*store the start position of the legal macro definition*/
            if (go_to_endmcr(file_in, &lineCount) == CRITICAL_ERROR) { /*if the macro definition is illegal, skip to the end of the macro definition*/
                criticalError = CRITICAL_ERROR;
                continue; /*skip to the next line*/
            }
            endPos = ftell(file_in) - (long)strlen(line) + 1; /*store the end position of the legal macro definition without*/
            trie_operation(&macrosRoot, word, &macroCount, insert); /*store the macro name in the trie with the future index inside the macroList array*/
            macroList = add_macro(macroList, macroCount++, startPos, endPos, macroLine); /*store the macro positions in the array of macros*/
            if (macroList == NULL) { /*if memory allocation for the new macro failed, delete the output file and return 0*/
                fclose(file_in);
                fclose(file_out);
                return CRITICAL_ERROR;
            }

        } else if (strcmp(word, "endmcr") == 0) { /*if the line is the end of the macro definition*/

            fprintf(stderr, "CRITICAL ERROR: at line %d - 'endmcr' found without 'mcr' initialization.\n", lineCount);
            criticalError = CRITICAL_ERROR;
            continue;

        } else if (trie_operation(&macrosRoot, word, &macroLine, search)) { /*if the line is a macro call*/

            originalPos = ftell(file_in); /*store current position in the input file to come back later*/
            fseek(file_in, macroList[macroLine].startPos, SEEK_SET); /*go to the start of the macro definition*/
            while (ftell(file_in) < macroList[macroLine].endPos && fgets(line, MAX_LINE_LENGTH, file_in)) { /*read line by line from the macro definition and put into file_out*/
                for (i = 0; i < strlen(line); i++) {
                    if (isspace(line[i])) {
                        continue;
                    }
                    break;
                }
                if (line[i] == ';' || line[i] == '\n') { /*skip comments and empty lines*/
                    check_length(file_in, line);
                    continue;
                } else if (strstr(line, "endmcr") != NULL) { /* Check if the line contains 'endmcr' */
                    continue;
                }
                fputs(line, file_out); /*put the line into the output file*/
            }
            fseek(file_in, originalPos, SEEK_SET); /*go back to the original position in the input file after reading macro definition*/
        } else { /*if the line is not a macro definition or a macro call, then it is a regular line. Put the line into the output file*/
            word[strlen(word)] = ' ';
            fputs(line, file_out);
            if (line[strlen(line) - 1] != '\n') {
                fputs("\n", file_out);
            }
        }
    }

    /*close files at the end and free memory*/
    fclose(file_in);
    fclose(file_out);
    free(macroList);
    return criticalError; /*return 1 if there was a critical error, 0 if there was no critical error*/ 
}

int validate_macro(char *macroName, int lineNum, macro **macroList) {
    char *extra;
    int tempIndex;

    if (macroName == NULL) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - missing macro definition.\n", lineNum);
    } else if (strlen(macroName) > MAX_MACRO_LENGTH) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro name can not be longer than 31 characters.\n", lineNum);
    } else if (trie_operation(&instructionsRoot, macroName, &tempIndex, search)) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro can not be defined with instruction name.\n", lineNum);
    } else if (trie_operation(&macrosRoot, macroName, &tempIndex, search)) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro already was defined at line %d.\n", lineNum, macroList[tempIndex]->lineNum);
    } else if (trie_operation(&directionsRoot, macroName, &tempIndex, search)) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro can not be defined with direction name.\n", lineNum);
    } else if (trie_operation(&registersRoot, macroName, &tempIndex, search)) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro can not be defined with register name.\n", lineNum);
    } else if (strcmp(macroName, "mcr") == 0 || strcmp(macroName, "endmcr") == 0) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro can not be defined as 'mcr' or as 'endmcr'.\n", lineNum);
    } else if (strcmp(macroName, ".define") == 0) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro name can not be defined as '.define' command.\n", lineNum);
    } else if (!isalpha(macroName[0])) {
        fprintf(stderr, "CRITICAL ERROR: at line %d - macro name must start with alphabetical letter.\n", lineNum);
    } else {
        extra = strtok(NULL, " \t\n"); 

        if (extra != NULL) { /*check if there is any text after the macro name*/
            fprintf(stderr, "CRITICAL ERROR: at line %d - extra text after the macro definition.\n", lineNum);
        } else {
            return SUCCESS; /*return 0 if the macro name is legal*/
        }
    }
    return CRITICAL_ERROR; /*return 1 if macro name is illegal*/
}

macro *add_macro(macro *macros, int macroCount, long startPos, long endPos, int macroLine) {

    macro *newMacros = (macro*)realloc(macros, (macroCount + 1) * sizeof(macro)); /*allocate memory for the new macro*/

    if (newMacros) { /*if memory allocation was successful, store the new macro positions in the array of macros*/
        newMacros[macroCount].startPos = startPos;
        newMacros[macroCount].endPos = endPos;
        newMacros[macroCount].lineNum = macroLine;
    } else {
        free(macros);
        fprintf(stderr, "memory allocation for new macro failed.\n");
        return NULL;
    }
    return newMacros; /*return the updated array of macros*/
}

int check_length(FILE *file_in, char *line) {
    char letter;
    int lineLength = strlen(line);
    int endOfLine = (line[lineLength - 1] == '\n');

    while (!endOfLine && !feof(file_in)) { /*if line longer than 80 chars, scan letter by letter until new line or end of file and return*/
        letter = fgetc(file_in);
        if (letter == '\n' || letter == EOF) {
            return 1; /*return 1 if line is longer than 80 chars. Critical if inside macro, non-critical if regular line.*/
        }
    }
    return SUCCESS; /*return 0 if line is shorter than 80 chars*/
}

int go_to_endmcr(FILE *file_in, int *lineCount) {
    char *word, line[MAX_LINE_LENGTH];
    int errorFlag = 0, i = 0;
    while (fgets(line, MAX_LINE_LENGTH, file_in)) { /*skip lines until endmcr is found or end of file*/
        for (i = 0; i < strlen(line); i++) {
            if (isspace(line[i])) {
                continue;
            }
            break;
        }
        (*lineCount)++;

        if (strstr(line, "endmcr") != NULL) { /*if endmcr is found, break the loop*/
            break;
        }

        if (line[i] == ';' || line[i] == '\n') {
            check_length(file_in, line);
            continue;
        }

        if (check_length(file_in, line)) {
            fprintf(stderr, "CRITICAL ERROR: at line %d - macro definition can not contain lines longer than 80 characters.\n", *lineCount);
            errorFlag = CRITICAL_ERROR;
        }
    }

    if (check_length(file_in, line)) { 
        fprintf(stderr, "ERROR: at line %d - line can not be longer than 80 characters.\n", *lineCount); /*regular and not a critical error because this line is outside of macro definition*/
    }
    word = strtok(line, " \t\n"); /*get the first word from the line*/
    if (strcmp(word, "endmcr") == 0) { /*check if the first word in the line is an end of macro definition*/
        word = strtok(NULL, " \t\n"); 
        if (word != NULL) { /*check if there is any text after endmcr*/
           fprintf(stderr, "CRITICAL ERROR: at line %d - extra text after end of macro definition.\n", *lineCount);
            errorFlag = CRITICAL_ERROR;
        } 
    } else { /*if the first word in the line is not an end of macro definition it is an error*/
            fprintf(stderr, "CRITICAL ERROR: at line %d - 'endmcr' must be the first word in the line.\n", *lineCount);
            errorFlag = CRITICAL_ERROR;
    }
    return errorFlag; /*return 1 if there was an error, 0 if there was no error*/
}
