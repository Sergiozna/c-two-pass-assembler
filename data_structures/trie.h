#ifndef __TRIE_H_
#define __TRIE_H_

#define PRINTABLE_ASCII_SIZE 95 /*Defines the size of the ASCII printable chars for trie nodes*/
#define ASCII_BASE ' ' /*ASCII value for 'a' used for indexing*/
#define REGISTER_SIZE 8 /*Defines the size of the registers array*/
#define DIRECTION_SIZE 4 /*Defines the size of the directions array*/
#define INSTRUCTION_SIZE 16 /*Defines the size of the instructions array*/

/**
 * @brief Structure representing a node in a trie.
 * 
 *        Each node contains an array of pointers to its children (one for each char of the ASCII printable characters),
 *        an int flag indicating if the node marks the end of a word (terminal),
 *        and an int orderNum indicating the order number of the word in the array
 *        (for example the order number of the word "abc" in the array ["abc", "def", "ghi"] is 0, the order number of "def" is 1, and so on)
 */
typedef struct trienode {
    struct trienode *children[PRINTABLE_ASCII_SIZE];
    int terminal;
    int orderNum;
} trienode;

/**
 * @brief Enum representing the operation number for the trie_operation function.
 * 
 *        The trie_operation function can perform two operations: insert and search.
 *        The insert operation inserts a word into the trie, and the search operation searches for a word in the trie.
 */
typedef enum operation_num {
    insert,
    search
} operation_num;

/**
 * @brief Allocates memory for a new trie node and initializes its fields.
 * 
 *        This function dynamically allocates memory for a new trienode and
 *        initializes its children array to NULL.
 *
 * @return A pointer to the newly created trienode; NULL if memory allocation fails.
 */
trienode *createnode();

/**
 * @brief Inserts a word into the trie or searches for a word in the trie.
 * 
 *        This function inserts a word into the trie if the operation number is insert,
 *        or searches for a word in the trie if the operation number is search.
 *        The function returns 1 if the operation is successful, 0 otherwise.
 *
 * @param root A pointer to the root of the trie.
 * @param word The word to insert or search for in the trie.
 * @param numInArray A pointer to an integer that will store the order number of the word in the array
 *                   or give the order number of the word in the array if the operation is search and the word is found.
 * @param opNum The operation number (insert or search).
 * @return for insert: 1 if the word already exists in the trie, 0 if the word is successfully inserted.
 *         for search: 1 if the word is found in the trie, 0 if the word is not found.
 */
int trie_operation(trienode **root, char *word, int *numInArray, int opNum);

/**
 * @brief Recursively frees the memory allocated for the trie.
 * 
 *        This function traverses the trie from the given root node and frees
 *        each node.
 *        It ensures that all the memory allocated for the trie is properly deallocated.
 * 
 * @param trie A pointer to the pointer of the root node of the trie.
 * */
void trie_free(trienode **root);

/**
 * @brief Initializes external roots and arrays.
 * 
 *        This function initializes external roots for the registers, macros, instructions, and directions.
 *        It also initializes arrays for the registers, macros, instructions, and directions.
 *        after initialization, the command words from our cusmot assembly language are inserted into the trie.
 *        The trie roots now can be used to search for the command words, insert macros and check syntax with them
 *        with a good time complexity.
 * 
 * @return 1 if the initialization is successful, 0 otherwise.
 */
int initialize_key_roots();

/**
 * @brief Frees the memory allocated for the external roots.
 * 
 *        This function frees the memory allocated for the external trie roots after we finished using them.
 *        It ensures that all the memory allocated for the external roots is properly deallocated.
 * */
void free_key_roots();

extern trienode *registersRoot; /*Root of the trie for the registers*/
extern trienode *macrosRoot; /*Root of the trie for the macros*/
extern trienode *instructionsRoot; /*Root of the trie for the instructions*/
extern trienode *directionsRoot; /*Root of the trie for the directions*/

extern char *registers[REGISTER_SIZE]; /*Array of the registers and its size*/
extern int registersSize;

extern char *directions[DIRECTION_SIZE]; /*Array of the directions and its size*/
extern int directionsSize;

extern char *instructions[INSTRUCTION_SIZE]; /*Array of the instructions and its size*/
extern int instructionsSize;

/*the macros will be inserted in the pre processing stage for future use.*/

#endif /*__TRIE_H_*/