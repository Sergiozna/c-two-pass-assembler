#ifndef __SYNTAX_TREE_H_
#define __SYNTAX_TREE_H_

#define ERROR_TEXT_LENGTH 200
#define MAX_LABEL_LENGTH 32

/*max numbers that can be stored into 14 bit binary code*/
#define MIN_DATA_NUM -8192
#define MAX_DATA_NUM 8191
/*max numbers that can be stored into 12 bit binary code*/
#define MIN_CODE_NUM -2048
#define MAX_CODE_NUM 2047
#define MEMORY_CHUNK 10 /*memory chunk for realloc*/
#define KEY_INDEX 1     /*index for arguments of .define line*/
#define VALUE_INDEX 3

/*macros for easy access to the abstract syntax tree*/
#define ERROR(err) sprintf(lineData.syntax_error, "%s", err)
#define ERROR_WITH_ARG(err, arg) sprintf(lineData.syntax_error, err, arg)
#define ERROR_PTR(err) sprintf(lineData->syntax_error, err)
#define OPERAND_PTR(opNum) (lineData->line_options.instruction.operands[(opNum)])
#define OPERAND(opNum) (lineData.line_options.instruction.operands[(opNum)])
#define DIRECTION_PTR (lineData->line_options.directive.direction_options)
#define DIRECTION (lineData.line_options.directive.direction_options)
#define IS_CONSTANT(i) (lineData.line_options.instruction.operands[(i)].constantFlag == 1) /*check if operand label is constant*/

#define ERROR_MEMORY_PTR \
    ERROR_PTR("Error: Memory allocation failed.\n")

#define ERROR_MEMORY \
    ERROR("Error: Memory allocation failed.\n")

/*check if number is in range of possible numbers that can be stored in our system*/
#define CHECK_NUMBER_RANGE(tempNum)                                                                                                    \
    if ((tempNum) < MIN_DATA_NUM || (tempNum) > MAX_DATA_NUM)                                                                          \
    {                                                                                                                                  \
        ERROR_PTR("data value is out of range of possible numbers that our system can work with. The range is from -8192 to 8191.\n"); \
    }

#define CHECK_CODE_RANGE(tempNum)                                                                                                      \
    if ((tempNum) < MIN_CODE_NUM || (tempNum) > MAX_CODE_NUM)                                                                          \
    {                                                                                                                                  \
        ERROR_PTR("code value is out of range of possible numbers that our system can work with. The range is from -2048 to 2047.\n"); \
    }

/** enum for function that checks if the label is valid, for handling errors based on the type of label
 *   (index of array, label first declaration, label in directive line, label in instruction line as an operand).
 */
enum label_check
{
    declaration,
    data_store,
    op,
    array_index
};

/**
 * @brief syntax struct to represent a single line of code in an easy way for future use
 *
 * This syntax struct is designed to represent a single line of code in a syntax analysis system
 * for an assembler that needs to parse and interpret code.
 * It includes fields for managing syntax errors, labeling lines,
 * and categorizing lines based on their content.
 * It also encapsulates various types of lines and their specific
 * attributes within nested enums and unions.
 *
 * @note By far the most stunning data structure that i have ever learned about.
 */
typedef struct syntax
{
    char syntax_error[ERROR_TEXT_LENGTH]; /*error message*/
    char *label;                          /*label of the line*/

    enum line_type
    { /*type of line*/
      empty_line,
      directive_line,
      instruction_line,
      const_def_line
    } line_type;

    union line_options
    { /*union for different types of lines*/
        struct directive
        { /*directive line*/
            enum direction_type
            { /*type of directive*/
              data_direct,
              string_direct,
              entry_direct,
              external_direct
            } direction_type;
            union direction_options
            { /*union for different types of directives*/
                struct data_array
                {                  /*data directive*/
                    int dataCount; /*number of data elements*/
                    struct data
                    { /*array struct to save data elements*/
                        enum data_type
                        { /*type of data*/
                          number_data,
                          def_label_data
                        } data_type;

                        union data_options
                        { /*union for different types of data*/
                            char *def_label;
                            int number;
                        } data_options;
                    } *data;
                } data_array;
                char *string;           /*string directive*/
                char *ent_or_ext_label; /*entry or external directive*/
            } direction_options;
        } directive;

        struct instruction
        { /*instruction line*/
            enum instruction_type
            { /*type of instruction*/
              mov,
              cmp,
              add,
              sub,
              not,
              clr,
              lea,
              inc,
              dec,
              jmp,
              bne,
              red,
              prn,
              jsr,
              rts,
              hlt
            } instruction_type;

            struct operands
            { /*array for storing up to 2 operands*/
                enum operand_type
                { /*type of operand*/
                  number_op,
                  label_op,
                  array_op,
                  register_op,
                  empty_op
                } operand_type;

                int constantFlag; /*flag for marking a legal constant label*/

                union operand_options
                { /*union for different types of operands*/
                    int number_operand;
                    char *label_operand;
                    int register_operand;

                    struct array_operand
                    {                      /*array operand struct*/
                        char *array_label; /*label of the array*/
                        enum array_type
                        { /*type of array index*/
                          array_label,
                          array_number
                        } array_type;
                        union index_type
                        { /*union for different types of array index*/
                            char *label_index;
                            int number_index;
                        } index_type;
                    } array_operand;

                } operand_options;

            } operands[2];
        } instruction;

        struct const_def
        {                     /*.define line*/
            char *definition; /*definition label*/
            int number;       /*definition value*/
        } const_def;

    } line_options;
} syntax;

/**
 * @brief Parses a single line of code to analyze its syntax and structure.
 *
 * This function takes a string representing a line of code and parses it to determine its syntax and semantics based
 * on predefined rules and tokens. It handles different types of lines such as directives, instructions, and definitions,
 * identifying labels, commands, and operands, and handling errors associated with incorrect syntax.
 *
 * @param line A pointer to the character array that holds the line to be parsed.
 * @return A syntax structure containing the parsed data of the line, including type and any syntax errors detected.
 *
 * The function works through several steps:
 * 1. Breaks the line into tokens.
 * 2. Checks for and handles any memory allocation issues.
 * 3. Parses potential labels and shifts token handling accordingly.
 * 4. Identifies and processes the command in the line.
 * 5. Depending on the command, it processes further arguments and checks for errors in syntax.
 * 6. Frees allocated memory before returning the result.
 *
 * Possible return states include:
 * - Empty lines return with a `line_type` of `empty_line`.
 * - Lines with syntax errors populate the `syntax_error` string within the `syntax` structure.
 * - Successfully parsed lines return their `line_type` set based on the parsed content (`directive_line`, `instruction_line`, etc.).
 *
 * @note the length of the lines is handled in the pre processor and the function gets the line parameter with no more than 80 characters.
 *       The function internally allocates memory for tokens and other temporary data structures, which are freed before returning.
 */
syntax parse_line(char *line);

/**
 * @brief Parses a string from a sequence of tokens and stores it in the syntax structure.
 *
 * This function extracts a string enclosed in double quotes from a list of tokens derived from a parsed line.
 * It verifies the format of the string, checks for proper enclosure in double quotes, and stores the extracted
 * string into the provided syntax structure's directive string field. Errors are handled and stored inside syntax struct through specific
 * error macros if the string does not meet expected conditions.
 *
 * @param tokens An array of pointers to every special symbol or start of an argument from the parsed line.
 * @param lineData A pointer to the syntax structure where the parsed string will be stored.
 * @param wordsCount The total number of tokens in the tokens array.
 * @param tokenIndex The current index in the tokens array where the string token starts.
 *
 * The function performs the following checks and operations:
 * - Verifies that the string starts and ends with double quotes.
 * - Checks that there are no extra characters beyond the closing double quote.
 * - Extracts the string and copies it to the syntax structure, ensuring memory allocation is successful.
 *
 * @note If there are syntax errors or memory allocation fails, the appropriate error macros are triggered.
 */
void parse_string(char **tokens, syntax *lineData, int wordsCount, int tokenIndex);

/**
 * @brief Parses data arguments from tokens and stores them in the syntax structure's data array.
 *
 * This function processes a segment of tokens representing data arguments,  and stores these data values or labels
 * in a dynamic array within the syntax structure. It handles numeric data and labels,
 * checking for valid syntax and memory constraints, and performs error handling where necessary.
 *
 * @param tokens An array of pointers to every special symbol or start of an argument from the parsed line.
 * @param lineData A pointer to the syntax structure where the parsed data will be stored.
 * @param wordsCount The total number of tokens in the tokens array.
 * @param tokenIndex The index in the tokens array from where the data tokens start.
 *
 * The function performs the following operations:
 * - Counts the number of data tokens and verifies their syntax.
 * - Allocates memory for the data array within the syntax structure based on the amount of data tokens.
 * - Iterates over each token, skipping commas and parsing numbers or labels, and then stores them appropriately in the data array.
 * - Performs range checks for numeric values to ensure they fit within the constraints of the 14-bit architecture.
 * - Handles errors related to incorrect token types, invalid numeric values, or memory allocation failures.
 *
 */
void parse_data(char **tokens, syntax *lineData, int wordsCount, int tokenIndex);

/**
 * @brief Parses the label from a line of tokens if present and validates its format.
 *
 * This function examines the initial tokens of a line to determine if a valid label is present. It checks the syntax
 * around the label, including the presence of a colon and appropriate spacing. If a label is correctly identified,
 * it is stored in the provided syntax structure. The function also handles various error conditions associated with
 * label parsing such as improper symbols, incorrect placement of colons, or unexpected tokens following the label.
 *
 * @param tokens An array of pointers to every special symbol or start of an argument from the parsed line.
 * @param lineData A pointer to the syntax structure where the parsed label, if valid, will be stored.
 * @param count The total number of tokens in the tokens array.
 *
 * The function performs the following checks:
 * - Confirms the first token is not a special symbol.
 * - Ensures the line has more than one word to qualify as a label presence.
 * - Checks for a colon directly following the first token without any spaces between them.
 * - Verifies that there is a space after the colon and if there are more arguments besides the label (label without arguments is illegal).
 * - Validates the label using valid_label function and stores it in the syntax structure if it is legal.
 * - Handles errors and memory issues throughout the parsing process.
 *
 */
void parse_label(char **tokens, syntax *lineData, int count);

/**
 * @brief Parses a '.define' statement to extract and store a constant definition in the syntax structure.
 *
 * This function processes a sequence of tokens that should form a constant definition statement in the format
 * '.define <key> = <value>'. It validates the structure of the statement, ensures the key and value are correct,
 * and stores the parsed information in the provided syntax structure. Error handling is integrated to manage
 * potential syntax issues and memory allocation failures.
 * Memory for temporary storage used in parsing, such as key and value strings, is managed internally and
 * freed before the function exits.
 *
 * @param tokens An array of pointers to every special symbol or start of an argument from the parsed line.
 * @param lineData A pointer to the syntax structure where the constant definition will be stored if successfully parsed.
 * @param wordsCount The total number of tokens in the tokens array.
 *
 * The function performs the following operations:
 * - Validates that the first token is not a special symbol and properly identifies the key.
 * - Ensures the presence of the '=' symbol following the key.
 * - Checks for the presence of a value after the '=' symbol and validates that it is a numeric value.
 * - Converts the string representation of the numeric value into an integer and checks its range for validity.
 * - Stores the key and numeric value in the syntax structure if all validations pass.
 * - Handles errors related to incorrect syntax, missing components, or memory allocation issues.
 *
 */
void parse_def(char **tokens, syntax *lineData, int wordsCount);

/**
 * @brief Validates a label based on its use case within assembly code and checks for naming constraints.
 *
 * This function checks if a given word argument qualifies as a valid label in our custom assembly language context, ensuring
 * it does not conflict with reserved keywords, follows naming conventions, and fits within specified length
 * limits. The validation adjusts based on the context in which the label is used, such as declarations, data storage,
 * operands, or array indices. Error messages are generated for various violations using predefined error macro.
 *
 * @param word A pointer to the character array representing the potential label to validate.
 * @param lineData A pointer to the syntax structure where errors will be reported and the potential label will be stored.
 * @param checkFlag An integer flag indicating the context in which the label is being validated. The flag can be
 *        `declaration`, `data_store`, `op`, or `array_index`, each corresponding to different validation rules and different error handling.
 *
 * The function conducts several checks:
 * - Ensures the label does not exceed the maximum allowed length.
 * - Verifies the label does not conflict with names of macros, registers, instructions, or directive keywords.
 * - Checks that the label starts with an alphabetical character and consists only of alphanumeric characters.
 * - Generates error messages specific to the context if any validation checks fail.
 *
 * @return Returns 1 if the label is valid under the given conditions, 0 otherwise.
 *
 * @note The function uses trie data structure to check for conflicts with reserved keywords and macros. It assumes
 *       that these structures are managed externally. Memory management for the `word` parameter and
 *       `lineData` structure is also handled outside this function.
 */
int valid_label(char *word, syntax *lineData, int checkFlag);

/**
 * @brief Splits a given line into tokens by identifying words and special symbols and returns a dynamic array of pointers to these tokens.
 *
 * This function parses a string line and allocates a dynamic array to store pointers to the start of each word and special symbol.
 * It skips leading spaces and separates tokens based on spaces and the presence of special symbols, dynamically adjusting the
 * memory allocated for storing the token pointers as needed. It helps in preprocessing lines for other parsing tasks.
 * The memory for the tokens freed at the end of the parsing process in the parse_line function to avoid memory leaks.
 *
 * @param line A pointer to the character array containing the line to be tokenized.
 * @param count A pointer to an integer where the function will store the number of tokens found in the line.
 * @param lineData A pointer to the syntax structure where any memory errors will be stored.
 *
 * The function performs the following operations:
 * - Skips any leading whitespace in the line.
 * - Iterates through the line character by character, checking for special symbols and word boundaries.
 * - Allocates or reallocates memory as needed to store pointers to the beginning of each word and special symbol.
 * - Sets the 'count' variable to the number of tokens identified.
 * - In the end adjusts the allocated memory to fit exactly the number of tokens.
 *
 * @return Returns a pointer to the array of token pointers if successful, or NULL if a memory allocation error occurs.
 *
 */
char **pointersToLine(char *line, int *count, syntax *lineData);

/**
 * @brief Parses operands from a tokenized instruction line and updates the syntax structure accordingly.
 *
 * This function analyzes tokens representing operands in an instruction line, determining the type and value of each operand.
 * It handles different operand types including registers, numbers, constants, and labels, and it checks for proper formatting and
 * sequence of operands. Errors are reported if the operand format does not meet the expected criteria.
 *
 * @param tokens An array of pointers to every special symbol or start of an argument from the parsed line.
 * @param lineData A pointer to the syntax structure where the parsed operands and any syntax errors will be stored.
 * @param wordsCount The total number of tokens in the tokens array.
 * @param tokenIndex A pointer to an integer that indicates the current index in the tokens array. This index is updated as tokens are parsed.
 * @param operandIndex An integer indicating whether the current operand to parse is the first (0) or second (1) operand in the instruction.
 *
 * The function performs the following operations:
 * - Checks if there are tokens left to parse; if not, it sets the current operand type to empty for the second operand.
 * - Identifies and parses register operands, immediate values (preceded by a '#'), or label operands based on the current token.
 * - Adjusts the token index to point to the next token after parsing the current operand.
 * - Verifies the presence of a comma if there is more than one operand in the instruction and checks for extraneous text after the operands.
 *
 */
void parse_operands(char **tokens, syntax *lineData, int wordsCount, int *tokenIndex, int operandIndex);

/**
 * @brief Frees allocated memory within a syntax structure based on its type and content.
 *
 * This function cleans up all dynamically allocated memory stored within a syntax structure. It takes into account
 * different types of lines such as directives, instructions, and constant definitions, and ensures that all associated
 * dynamic memory is properly freed. This includes labels, directive-specific data, operands, and constant definition strings.
 *
 * @param lineData A pointer to the syntax structure whose contents need to be freed.
 *
 * The function performs the following operations:
 * - Frees the main label of the syntax structure if it exists.
 * - Depending on the line type, it:
 *   - For directive lines, frees memory associated with different directives (data arrays, strings, entry/external labels).
 *   - For instruction lines, frees memory for operand-related data such as labels or array indices.
 *   - For constant definition lines, frees the constant definition string.

 * @note This function is called to prevent memory leaks whenever a syntax structure is no longer needed
 *       (at the end of each line parsing in firstPass and secondPass stage).
 */
void free_syntax(syntax *lineData);

#endif /*__SYNTAX_TREE_H_*/