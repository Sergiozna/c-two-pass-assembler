#include "../data_structures/trie.h"
#include "../main_assembler/libraries.h"

/*set roots for commands from assembly language and macro root to NULL*/
trienode *registersRoot = NULL;
trienode *macrosRoot = NULL;
trienode *instructionsRoot = NULL;
trienode *directionsRoot = NULL;

trienode *createnode() {
    trienode *newnode = calloc(1, sizeof(*newnode)); /*allocate memory for children root*/
    if (newnode == NULL) {
        fprintf(stderr, "ERROR: Memory allocation for newnode failed.\n");
        return NULL;
    }
    return newnode;
}

int trie_operation(trienode **root, char *word, int *numInArray, int opNum) {
    char letter; /*To store current letter of certain word*/
    trienode *tmp; /*Future pointer to store characters from root to the end of each word*/
    int i; /*index for each char of a word in a loop*/
    
    size_t wordSize = strlen(word);
    tmp = *root; /*set pointer to start of the trie*/

    for (i = 0; i < wordSize; i++) {
        letter = word[i];
        if(tmp->children[(letter) - ASCII_BASE] == NULL) { /*If letter does not exists at this point after certain sequence*/
            if (opNum == insert) { /*If we are inserting a word, create a new node for the letter*/
                tmp->children[(letter) - ASCII_BASE] = createnode();
            }
            else if (opNum == search) return 0; /*If we are searching for a word and the letter does not exist, return 0*/
        }
        tmp = tmp->children[(letter) - ASCII_BASE]; /*Move to next node*/
    }

    if (tmp->terminal) { /*after passing through the entire word check if already exist*/
        if (opNum == insert) return 1; /*If we are inserting a word and it already exists, return 1*/
        else if (opNum == search) { /*If we are searching for a word and it exists, set the int pointer to the index of the word in the array/order and return 1*/
            *numInArray = tmp->orderNum;
            return 1;
        }
    } else { /*If the word does not exist*/
        if (opNum == insert) { /*If we are inserting a word, set the terminal flag to 1 and set the int pointer to the index of the word in the array/order*/
            tmp->terminal = 1;
            tmp->orderNum = *numInArray; 
        }
    } 
    return 0; /*If we are searching for a word and it does not exist, return 0*/
              /*If we are inserting a word and it does not exist, return 0*/
              /*the return value of insert operation does not matter, it acts like a void function.*/
}

/**
 * helper function for trie_free
 * recursively frees all sub nodes in the trie and sets them to NULL
*/
static void trie_free_sub(trienode *node_i) {
    int i;
    for (i = 0; i < PRINTABLE_ASCII_SIZE; i++) {
        if (node_i->children[i] != NULL) {
            trie_free_sub(node_i->children[i]); /*Recursive call until last letter for each sub node*/
            node_i->children[i] = NULL;
        }
    }
    free(node_i); /*Free allocated current node*/
}

void trie_free(trienode **trie) {
    int i;
    trienode *t;
    if (*trie != NULL) {
        t = *trie;
        for (i = 0; i < PRINTABLE_ASCII_SIZE; i++) { /*For each child*/
            if (t->children[i] != NULL) {
                trie_free_sub(t->children[i]); /*Call to reach the end of every word and free it from the end*/
            }
        }
        free(*trie); /*Final deallocation*/
        (*trie) = NULL;
    }
}

int initialize_key_roots() {
    int i;

    char *registers[REGISTER_SIZE] = {"r0","r1", "r2", "r3", "r4", "r5", "r6", "r7"};
    int registersSize = sizeof(registers) / sizeof(registers[0]);

    char *directions[DIRECTION_SIZE] = {".data", ".string",".entry", ".extern"};
    int directionsSize = sizeof(directions) / sizeof(directions[0]);

    char *instructions[INSTRUCTION_SIZE] = {
        "mov", "cmp", "add", "sub", "not", "clr", "lea", "inc", "dec", "jmp",
        "bne", "red", "prn", "jsr", "rts", "hlt"};
    int instructionsSize = sizeof(instructions) / sizeof(instructions[0]);

    macrosRoot = createnode();
    directionsRoot = createnode();
    registersRoot = createnode();
    instructionsRoot = createnode();

/*If any of the roots got allocation problem, free all of them and return 0*/
    if (!registersRoot || !macrosRoot || !instructionsRoot || !directionsRoot) {
        if (registersRoot) trie_free(&registersRoot);
        if (macrosRoot) trie_free(&macrosRoot);
        if (instructionsRoot) trie_free(&instructionsRoot);
        if (directionsRoot) trie_free(&directionsRoot);
        return 0;
    }

/*Insert all registers, instructions and directions to their roots*/
    for (i = 0; i < registersSize; i++) { 
        trie_operation(&registersRoot, registers[i], &i, insert);
    }

    for (i = 0; i < instructionsSize; i++) {
        trie_operation(&instructionsRoot, instructions[i], &i, insert);
    }

    for (i = 0; i < directionsSize; i++) {
        trie_operation(&directionsRoot, directions[i], &i, insert);
    }

    return 1;
}

/*Free all roots after use*/
void free_key_roots() {
    trie_free(&registersRoot);
    trie_free(&instructionsRoot);
    trie_free(&directionsRoot);
    trie_free(&macrosRoot);
}