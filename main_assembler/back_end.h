#ifndef __BACK_END_H_
#define __BACK_END_H_

#include "../compiler/compiler.h"
#include <sys/stat.h>


/**
 * @brief Frees all allocated memory associated with the file_data structure, including code arrays and symbol tables.
 *
 * @param fileData Pointer to the file_data structure to be cleaned up.
 */
void free_file_data(file_data *fileData);

/**
 * @brief Frees memory allocated for the symbol table.
 *
 * @param symbols Pointer to the symbol_table to be freed.
 */
void free_symbol_table(symbol_table *symbols);

/**
 * @brief Deletes a file from the filesystem if it exists.
 *
 * @param filename The name of the file to delete.
 */
void delete_file(char *filename);

/**
 * @brief Appends a specified ending to a base filename.
 *
 * @param filename The base filename.
 * @param ending The string to append (.as, .am, .ob, .ent, .ext).
 * @return A new string with the ending appended, or NULL if memory allocation fails.
 */
char* addEnding(char* filename, char* ending);

/**
 * @brief Manages the pre-processing stage of the assembly language compilation process.
 *
 * This function initializes trie roots for symbol lookup and macro storage, processes macro definitions,
 * and handles the overall setup for macro expansion. It reads the source file, applies macro expansions, and prepares
 * the file for the parsing stage.
 * Errors during file operations or initial setup are reported directly to stderr.
 * 
 * @param fileArg The base name of the source file to be processed.
 * @return Returns CRITICAL_ERROR on failure, SUCCESS on success.
 */
int preProcStage(char *fileArg);

/**
 * @brief Conducts the parsing stage of the assembly language compilation process (firstPass and secondPass).
 *
 * Parses the pre-processed source file with .am ending, builds the symbol table, and translates assembly instructions
 * and directives into binary machine code. This stage also handles the renaming of the output file from
 * the preprocessing stage to a final assembly file (.am).
 *
 * @param fileArg The base name of the assembly file to be processed.
 * @return A file_data structure containing the results of the parsing stage, including any error flags that are marking
 *         if we continue to the execution of ob, ent and ext files or deallocate memory for our data structures (like symbol_table) and skip to the next file.
 */
file_data parseStage(char *fileArg);

/**
 * @brief Handles the execution stage of the assembly language compilation process, generating object, entry and extern files.
 *
 * This function generates object files and optional external and entry files based on the symbol information
 * and compiled data from the parsing stage (by calling helping functions for file execution).
 * It manages file creation, error checking, and final output generation
 * with proper memory deallocation for file names and deleting them if occurs an error.
 *
 * @param dataStructure Pointer to the file_data structure containing compiled data and symbol information.
 * @param fileArg The base name of the assembly file being compiled.
 * @return Returns CRITICAL_ERROR on failure, SUCCESS on successful execution of all stages.
 */
int fileExecutionStage(file_data *dataStructure, char *fileArg);

/**
 * @brief Generates the object file (.ob) from compiled data. The file contains the machine code translated to 4-digit base code.
 *
 * @param dataStructure Pointer to the file_data structure containing compiled machine codes.
 * @param fileName The name of the file to which the object code will be written.
 * @return Returns SUCCESS on successful file creation, CRITICAL_ERROR on failure to open or write to the file.
 */
int obExecutionStage(file_data *dataStructure, char *fileName);

/**
 * @brief Generates the entry file (.ent) listing all entry symbols and their definition addresses.
 *
 * @param dataStructure Pointer to the file_data structure containing symbol information.
 * @param fileName The name of the file to which entry symbols and their addresses will be written.
 * @return Returns SUCCESS on successful file creation, CRITICAL_ERROR on failure to open or write to the file.
 */
int entExecutionStage(file_data *dataStructure, char *fileName);

/**
 * @brief Generates the external file (.ext) listing all external symbols and their appearance addresses.
 *
 * @param dataStructure Pointer to the file_data structure containing symbol information.
 * @param fileName The name of the file to which external symbols and their usage addresses will be written.
 * @return Returns SUCCESS on successful file creation, CRITICAL_ERROR on failure to open or write to the file.
 */
int extExecutionStage(file_data *dataStructure, char *fileName);

#endif /* __BACK_END_H_ */