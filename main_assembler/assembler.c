/**
 * @file assembler.c
 * @author Sergey Babchenko
 * @brief Assembler for Project C, C Lab course - 20465.
 * @version 0.1
 * @date 2024-04-23
 * 
 * @copyright Copyright (c) 2024
 */

#include "../main_assembler/back_end.h"
#include "../pre_processor/pre_processor.h"

/**
 * @brief Assembly compiler. Orchestrates the compilation process for one or more input files.
 *
 * This function takes command-line arguments representing custom assembly source files and processes each one sequentially.
 * It handles the full lifecycle of assembly compilation, which includes pre-processing, parsing (first pass and second pass), and execution stages (.ob, .ent, .ext files).
 * Each stage is managed through specific functions designed to handle various aspects of the assembly language,
 * including macro expansion, symbol table construction, machine code generation, and file output.
 *
 * @param argc The number of command-line arguments.
 * @param argv Array of command-line arguments where argv[0] is the program name and subsequent elements are file names.
 * @return Returns EXIT_SUCCESS if all files are processed without critical errors, otherwise returns EXIT_FAILURE.
 *
 * Detailed Process:
 * 1. If no files are provided, an error is reported, and the program exits with failure.
 * 2. Each file name from the argv array is processed in sequence:
 *    a. The pre-processing stage expands macros from .as file and prepares the .am file for parsing.
 *    b. The parsing stage performs a lexical and syntax analysis of the pre-processed file, builds a symbol table, and translates assembly instructions
 *       into a binary machine code.
 *    c. The execution stage generates the final machine code output based on 4 Base code (*, #, %, !) and any related files (.ob, .ent, .ext).
 * 3. After processing each file, resources are cleaned up regardless of success or failure, preparing for the next file.
 * 4. The process continues for all files provided. If any file fails at any stage, the process notes the error but continues to the next file.
 * 5. At the end of processing all files, a final status message indicates the overall result of the compilation process.
 *
 * Error Handling:
 * - Each stage can report a critical error, which stops further processing of the current file but not the entire program.
 * - Resources allocated during processing (e.g., dynamically allocated memory for structures, opened files) are freed or closed
 *   appropriately to prevent memory leaks or resource locks.
 *
 * @note: This function controls the flow of the entire assembly process, coordinating between different components of the
 * compiler backend and ensuring robust error handling and resource management.
 */
int main(int argc, char* argv[]) {
    int i, errorFlag = SUCCESS;
    file_data dataStructure = {0}, *dataStructurePtr = NULL;
    dataStructurePtr = &dataStructure;
    if (argc < 2) {
        fprintf(stderr, "ERROR: No input files provided for the assembler.\n");
        return EXIT_FAILURE;
    }

    for (i = 1; i < argc; i++) {
        if (preProcStage(argv[i]) == CRITICAL_ERROR) { /* Pre-processor stage */
            printf("Moving to the next file if exist.\n\n");
            errorFlag = CRITICAL_ERROR;
            free_key_roots(); 
            continue;
        }

        *dataStructurePtr = parseStage(argv[i]); /* Parsing stage returns the full data of parsed file*/
        if (dataStructure.errorFlag == CRITICAL_ERROR) {
            printf("Moving to the next file if exist.\n\n");
            errorFlag = CRITICAL_ERROR;
            dataStructurePtr = &dataStructure; /* Reset the pointer to the clean initialized structure */
            free_key_roots();
            continue;
        }

        if (fileExecutionStage(dataStructurePtr, argv[i]) == CRITICAL_ERROR) { /* Execution stage of .ob .ent .ext files */
            printf("Moving to the next file if exist.\n\n");
            errorFlag = CRITICAL_ERROR;
            free_file_data(dataStructurePtr); /* Free the data structure */
            dataStructurePtr = &dataStructure; /* Reset the pointer to the clean initialized structure */
            free_key_roots();
            continue;
        }

        printf("File %s.as was successfully assembled.\n\n", argv[i]);
        printf("Moving to the next file if exist.\n\n");
        free_file_data(dataStructurePtr);  /* Free the data structure including the symbol table and the binary code arrays*/
        dataStructurePtr = &dataStructure;
        free_key_roots(); /* Free the trie roots of macros and key commands of the assembly */
    }

    printf("All files were processed.\n");

    if (errorFlag == CRITICAL_ERROR) { /* If any file failed to assemble at any stage */
        fprintf(stderr, "ERROR: One or more files failed to assemble.\n");
    }

    return errorFlag ? EXIT_FAILURE : EXIT_SUCCESS;
}
