#ifndef __PRE_PROCESSOR_H_
#define __PRE_PROCESSOR_H_

#define MAX_MACRO_LENGTH 31 /* 30 characters + 1 for null terminator */

typedef struct macro { /* struct to store macro information */
    long startPos; /*position to start of defenition*/
    long endPos;    /*position to end of defenition*/
    int lineNum;   /*line where the macro name was defined*/
} macro;

/**
 * @brief Processes a source file to expand macros and produce an output file with expanded code.
 *
 * This function reads an input file containing macro definitions and uses defined macros,
 * expanding them in-place in the output file. It handles file I/O, macro definition, macro expansion,
 * and error handling related to file operations and macro syntax validation.
 * 
 * This function manages all aspects of file handling including opening, reading, writing, and closing files.
 * It also manages memory for dynamically stored macro definitions and insert macros into an external trie.
 * 
 * @param filename The name of the file containing the source code with macros.
 * @return Returns `CRITICAL_ERROR` if a critical error occurs during processing, otherwise returns `SUCCESS`.
 */
int process_macro(char *filename);

/**
 * @brief Validates a macro name against various constraints and checks if it conflicts with other symbols.
 *
 * Ensures that the macro name is not already defined, does not match any commands of our assembly language or symbols,
 * and adheres to naming conventions. Reports detailed errors for any violations encountered.
 *
 * @param macroName The macro name to validate.
 * @param lineNum The line number in the source file where the macro is defined.
 * @param macroList Pointer to the array of macros struct in case macro already defined and the trie returned to us its index in the macroList.
 * @return Returns `CRITICAL_ERROR` if the macro name is invalid, otherwise returns `SUCCESS`.
 */
int validate_macro(char *macroName, int lineNum, macro **macroList);

/**
 * @brief Adds a new macro definition to the list of macros, reallocating memory as necessary.
 *
 * Stores the positions of the start and end of the macro definition in the source file along with the line number.
 * the macro struct of positions used to print the macro definition from the source file between
 * the positions when the macro encountered in the source file.
 *
 * @param macros Pointer to the current list of macros.
 * @param macroCount The current amount of defined legal macros.
 * @param startPos The position in the file where the macro definition starts.
 * @param endPos The position in the file where the macro definition ends.
 * @param macroLine The line number where the macro is defined.
 * @return Returns a pointer to the updated list of macros or NULL if memory allocation fails.
 */
macro *add_macro(macro *macros, int macroCount, long startPos, long endPos, int macroLine);

/**
 * @brief Checks if the current line exceeds the maximum allowed length (81 chars with '\n' included).
 *
 * This function scans the remaining characters in a line to determine if it's longer than the maximum allowed,
 * and by that make sure that next line call with fgets will be a new line and not a part of the current line.
 * Important function for printing the lines correctly.
 *
 * @param file_in Pointer to the FILE object from which the line is read.
 * @param line Pointer to the line being checked.
 * @return Returns `CRITICAL_ERROR` if the line is longer than allowed, otherwise returns `SUCCESS`.
 */
int check_length(FILE *file_in, char *line);

/**
 * @brief Advances the file pointer to the end of a macro definition, skipping all intermediate lines.
 *
 * Detects and handles lines within macro definitions, ensuring that no line exceeds the maximum length
 * with the check_length function and that the macro ends correctly with 'endmcr'.
 * This function is used to skip illegal macros or to reach the end of a valid macro definition for setting the end position.
 *
 * @param file_in Pointer to the FILE object for the source code.
 * @param lineCount Pointer to the variable tracking the current line number.
 * @return Returns `CRITICAL_ERROR` if an error occurs within the macro or if 'endmcr' is not the first word in its line, otherwise returns `SUCCESS`.
 */
int go_to_endmcr(FILE *file_in, int *lineCount);

#endif /*__PRE_PROCESSOR_H_*/