#include "../main_assembler/libraries.h"
#include "../data_structures/trie.h"
#include "../data_structures/syntax_tree.h"

static int is_num(char *word)
{ /*check if an array of chars represent a number*/
    int i = 0;

    if (word[i] == '+' || word[i] == '-')
        i++; /*check if number starts with positive or negative symbol*/

    for (; word[i] != '\0'; i++)
    { /*check if the rest of the word is a number char by char*/
        if (!isdigit(word[i]))
        {
            return 0;
        }
    }
    return 1;
}

static int is_special_symbol(char c)
{
    return c == ':' || c == ',' || c == '#' || c == '[' || c == ']' || c == '"' || c == '='; /*return 1 if the char is one of the symbols, otherwise return 0*/
}

static int is_delimiter(char c)
{
    return isspace((unsigned char)c) || is_special_symbol(c); /*check if the char is a space or a special symbol*/
}

static char *my_strdup(const char *source, size_t length)
{
    char *destination = malloc(length + 1); /*allocate memory for the string*/
    if (destination)
    { /*if the allocation was successful store string data*/
        memcpy(destination, source, length);
        destination[length] = '\0';
    }
    return destination; /*return the string, other functions check if returned null and behave by the situation*/
}

static char *store_token(char **tokens, int index)
{
    char *start = NULL, *end = NULL, *token = NULL; /*initialize variables for first and last char of the token, and the token itself*/
    size_t tokenLength;

    start = tokens[index];
    end = start;
    while (*end != '\0' && !is_delimiter(*end))
        end++;                             /*if the char is not a space or a special symbol go to next char*/
    tokenLength = end - start;             /*store tokens length*/
    token = my_strdup(start, tokenLength); /*store the token as a string*/
    return token;
}

static int count_data_tokens(char **tokens, int wordsCount, syntax *lineData, int tokenIndex)
{
    int i, count = 0, commaFlag = 1;
    if (*tokens[tokenIndex] == ',')
    { /*check if the first token is a comma*/
        ERROR_PTR("illegal comma at the start of the data storing line.\n");
    }
    else if (*tokens[wordsCount - 1] == ',')
    { /*check if the last token is a comma*/
        ERROR_PTR("illegal comma at the end of the data storing line.\n");
    }
    else
    { /*if the first and the last tokens are not commas, then check the rest of the tokens and count them*/
        for (i = tokenIndex; i < wordsCount; i++)
        {
            if (*tokens[i] == ',')
            { /*if the token is a comma, check if there are consecutive commas*/
                if (commaFlag)
                { /*if there are consecutive commas, then it is an error*/
                    ERROR_PTR("consecutive commas in data storing line.\n");
                    break;
                }
                else
                { /*if the comma is not consecutive, then it is a legal comma, turn on the flag*/
                    commaFlag = 1;
                }
            }
            else
            { /*if the token is not a comma, then it is a data argument*/
                if (commaFlag)
                { /*if the comma flag is on, then it is a legal data argument*/
                    count++;
                    commaFlag = 0;
                }
                else
                { /*if the comma flag is off, then it is an error*/
                    ERROR_PTR("missing comma between data arguments.\n");
                    break;
                }
            }
        }
    }

    if (lineData->syntax_error[0] != '\0')
    { /*if error occurs then return -1*/
        return -1;
    }
    return count;
}

static int parse_register_op(char **tokens, syntax *lineData, int *tokenIndex, int operandIndex)
{ /*helper function for parse_operands function*/
    char *operand = NULL;
    int tempNum;
    operand = store_token(tokens, *tokenIndex);
    if (!operand)
    {
        ERROR_MEMORY_PTR;
    }
    else if (trie_operation(&registersRoot, operand, &tempNum, search))
    { /*check if the operand is a register. If true, store it*/
        OPERAND_PTR(operandIndex).operand_type = register_op;
        OPERAND_PTR(operandIndex).operand_options.register_operand = tempNum;
        free(operand);
        return 1;
    }
    if (operand)
        free(operand);
    return 0;
}

static void parse_num_or_const_op(char **tokens, syntax *lineData, int *tokenIndex, int wordsCount, int operandIndex)
{ /*helper function for parse_operands function*/
    char *operand = NULL;
    int tempNum;
    operand = store_token(tokens, *tokenIndex); /*store the token as a string with a null terminator for syntax check*/
    if (!operand)
    {
        ERROR_MEMORY_PTR;
    }
    else
    {
        if (is_num(operand))
        { /*check if the operand is a number*/
            tempNum = atoi(operand);
            CHECK_CODE_RANGE(tempNum)
            else
            {
                OPERAND_PTR(operandIndex).operand_type = number_op;
                OPERAND_PTR(operandIndex).operand_options.number_operand = tempNum;
            }
        }
        else if (valid_label(operand, lineData, op))
        { /*check if the operand is a legal label*/
            OPERAND_PTR(operandIndex).operand_type = label_op;
            OPERAND_PTR(operandIndex).constantFlag = 1; /*set the constant flag to 1 to indicate that the operand label is a constant and must be treated like a number*/
            OPERAND_PTR(operandIndex).operand_options.label_operand = my_strdup(operand, strlen(operand));
            if (OPERAND_PTR(operandIndex).operand_options.label_operand == NULL)
            {
                ERROR_MEMORY_PTR;
            }
        }
    }
    if (operand)
        free(operand);
    return;
}

static void parse_array_op(char **tokens, syntax *lineData, int *tokenIndex, int wordsCount, char *arrLabel, int operandIndex)
{ /*helper function for parse_operands function*/
    int tempNum;
    char *arrayIndex = NULL;
    if (isspace((unsigned char)*(tokens[*tokenIndex] - 1)))
    {
        ERROR_PTR("illegal space between the array operand label name and the opening bracket.\n");
    }
    else if (wordsCount > *tokenIndex + 1)
    {
        (*tokenIndex)++;
        if (*tokens[*tokenIndex] == ']')
        {
            ERROR_PTR("array operand without index.\n");
        }
        else if (wordsCount > *tokenIndex + 1)
        {
            if (*tokens[*tokenIndex + 1] != ']')
            {
                ERROR_PTR("missing array operand closing bracket or too many arguments for array index.\n");
            }
            else
            {
                arrayIndex = store_token(tokens, *tokenIndex);
                if (!arrayIndex)
                {
                    ERROR_MEMORY_PTR;
                }
                else if (is_num(arrayIndex))
                { /*check if the index is a number*/
                    tempNum = atoi(arrayIndex);
                    CHECK_CODE_RANGE(tempNum)
                    else
                    {
                        OPERAND_PTR(operandIndex).operand_type = array_op;
                        OPERAND_PTR(operandIndex).operand_options.array_operand.array_type = array_number;
                        OPERAND_PTR(operandIndex).operand_options.array_operand.index_type.number_index = tempNum;
                        OPERAND_PTR(operandIndex).operand_options.array_operand.array_label = my_strdup(arrLabel, strlen(arrLabel));
                        if (OPERAND_PTR(operandIndex).operand_options.array_operand.array_label == NULL)
                            ERROR_MEMORY_PTR;
                    }
                }
                else if (valid_label(arrayIndex, lineData, array_index))
                { /*check if the index is a legal label*/
                    OPERAND_PTR(operandIndex).operand_type = array_op;
                    OPERAND_PTR(operandIndex).operand_options.array_operand.array_type = array_label;
                    OPERAND_PTR(operandIndex).operand_options.array_operand.index_type.label_index = my_strdup(arrayIndex, strlen(arrayIndex));
                    OPERAND_PTR(operandIndex).operand_options.array_operand.array_label = my_strdup(arrLabel, strlen(arrLabel));
                    if (OPERAND_PTR(operandIndex).operand_options.array_operand.index_type.label_index == NULL || OPERAND_PTR(operandIndex).operand_options.array_operand.array_label == NULL)
                        ERROR_MEMORY_PTR;
                }
            }
        }
        else
        {
            ERROR_PTR("illegal array operand. Missing closing bracket.\n");
        }
    }
    else
    {
        ERROR_PTR("illegal array operand. Missing index and closing bracket.\n");
    }
    (*tokenIndex)++;
    if (arrayIndex)
        free(arrayIndex);
    return;
}

static void parse_label_op(char **tokens, syntax *lineData, int *tokenIndex, int wordsCount, int operandIndex)
{ /*helper function for parse_operands function*/
    char *operand = NULL;

    operand = store_token(tokens, *tokenIndex);
    if (!operand)
    {
        ERROR_MEMORY_PTR;
    }
    else if (valid_label(operand, lineData, op))
    { /*check if the label is a legal label*/
        if (wordsCount > *tokenIndex + 1)
        {
            if (*tokens[*tokenIndex + 1] == '[')
            { /*check for potential array operand*/
                (*tokenIndex)++;
                parse_array_op(tokens, lineData, tokenIndex, wordsCount, operand, operandIndex);
            }
        }
        if (lineData->syntax_error[0] == '\0' && OPERAND_PTR(operandIndex).operand_type != array_op)
        { /*store label as an operand if it is not an array operand or has no error*/
            OPERAND_PTR(operandIndex).operand_type = label_op;
            OPERAND_PTR(operandIndex).constantFlag = 0; /*set the constant flag to 0 to indicate that the operand label is not a constant and must be treated like a label*/
            OPERAND_PTR(operandIndex).operand_options.label_operand = my_strdup(operand, strlen(operand));
            if (OPERAND_PTR(operandIndex).operand_options.label_operand == NULL)
                ERROR_MEMORY_PTR;
        }
    }

    if (operand)
        free(operand);
    return;
}

syntax parse_line(char *line)
{
    int place, wordsCount, firstOp, secondOp, tokenIndex = 0;
    char *word = NULL, **tokens = NULL;
    syntax lineData = {0};

    tokens = pointersToLine(line, &wordsCount, &lineData); /*set pointers to every important symbol and start of word*/
    if (!tokens)
        return lineData; /*if memory problem, return*/

    if (wordsCount == 0)
    { /*no tokens, line empty*/
        lineData.line_type = empty_line;
        return lineData;
    }

    parse_label(tokens, &lineData, wordsCount); /*parse first word in the line and store as label if legal label exists*/

    if (lineData.syntax_error[0] != '\0')
    { /*if error occurs while parsing the label then return the error*/
        free(tokens);
        return lineData;
    }

    if (lineData.label != NULL && lineData.label[0] != '\0')
    { /*if label exists then skip to the next word*/
        tokenIndex = 2;
    }

    word = store_token(tokens, tokenIndex); /*store the command argument for future check*/
    if (!word)
    { /*if memory allocation failed*/
        ERROR_MEMORY;
        free(tokens);
        return lineData;
    }

    tokenIndex++; /*move index to access the next word*/

    if (strcmp(word, ".define") == 0)
    { /*if the argument is .define, analyze .define line*/

        if (lineData.label != NULL && lineData.label[0] != '\0')
        {
            ERROR("constant defining must be without label before.\n");
        }
        else if (wordsCount == tokenIndex)
        {
            ERROR("'.define' without arguments. must be '.define <key> = <value>'.\n");
        }
        else if (isspace(*(tokens[tokenIndex] - 1)) == 0)
        {
            ERROR("must be space between the '.define' and the constant definition name.\n");
        }
        else if (wordsCount > 4)
        {
            ERROR("too many arguments for '.define'.\n");
        }
        else
        {                                             /*if everything is ok then parse the .define line*/
            lineData.line_type = const_def_line;      /*set line type*/
            parse_def(tokens, &lineData, wordsCount); /*parse the .define line and store the arguments if everything is legal*/
        }
    }
    else if (trie_operation(&directionsRoot, word, &place, search))
    {                                                           /*if the argument is a directive type, analyze directive line*/
        lineData.line_type = directive_line;                    /*set line type*/
        lineData.line_options.directive.direction_type = place; /*set directive type by index of the type in the trie with constant definitions we defined as extern*/

        if (wordsCount == tokenIndex)
        { /*if there is no arguments for the directive*/
            if (place == data_direct)
            {
                DIRECTION.data_array.data = malloc(1 * sizeof(struct data));
                if (!DIRECTION.data_array.data)
                    ERROR_MEMORY;
                else
                {
                    DIRECTION.data_array.dataCount = 1;
                    DIRECTION.data_array.data[0].data_options.number = 0; /*data type without arguments counts as data that stores zero value*/
                }
            }
            else if (place == string_direct)
            {
                DIRECTION.string = NULL; /*string type without arguments counts as empty string*/
            }
            else if (place == entry_direct || place == external_direct)
            {
                ERROR_WITH_ARG("no argument for %s directive.\n", word); /*entry and external directives must have an argument*/
            }
        }
        else
        { /*else there are arguments for directive line*/
            if (!isspace(*(tokens[tokenIndex] - 1)))
            {
                ERROR("must be space between the directive command and next argument.\n");
            }
            else if (place == data_direct)
            {
                parse_data(tokens, &lineData, wordsCount, tokenIndex); /*if data type, parse and store data into syntax tree*/
            }
            else if (place == string_direct)
            {
                parse_string(tokens, &lineData, wordsCount, tokenIndex); /*same for string*/
            }
            else if (place == entry_direct || place == external_direct)
            { /*same for extern and entry*/
                if (lineData.label != NULL)
                {
                    lineData.label[0] = '\0'; /*label before entry or extern declaration is not important*/
                }
                free(word);
                word = store_token(tokens, tokenIndex);
                if (!valid_label(word, &lineData, declaration))
                {
                }
                else if (wordsCount > tokenIndex + 1)
                {
                    ERROR_WITH_ARG("too many arguments for %s directive.\n", word);
                }
                else
                {
                    DIRECTION.ent_or_ext_label = my_strdup(word, strlen(word)); /*store the definition of the entry or external directive*/
                    if (DIRECTION.ent_or_ext_label == NULL)
                        ERROR_MEMORY;
                }
            }
        }
    }
    else if (trie_operation(&instructionsRoot, word, &place, search))
    { /*if the argument is an instruction type, analyze instruction line*/
        lineData.line_type = instruction_line;
        lineData.line_options.instruction.instruction_type = place;

        if (wordsCount == tokenIndex)
        { /*if there is no arguments for the instruction*/
            OPERAND(0).operand_type = empty_op;
            OPERAND(1).operand_type = empty_op;
            firstOp = empty_op;
            secondOp = empty_op;
        }
        else if (!isspace(*(tokens[tokenIndex] - 1)))
        { /*space check*/
            ERROR("must be space between the instruction and first operand.\n");
        }
        else
        {                                                                  /*if there are arguments for the instruction*/
            parse_operands(tokens, &lineData, wordsCount, &tokenIndex, 0); /*parse first operand*/
            if (lineData.syntax_error[0] == '\0')
            { /*if the first operand is legal, store type then parse the second operand if exist*/
                firstOp = OPERAND(0).operand_type;
                tokenIndex++;
                parse_operands(tokens, &lineData, wordsCount, &tokenIndex, 1);
                if (lineData.syntax_error[0] == '\0')
                { /*if the second operand is legal store the operand type*/
                    secondOp = OPERAND(1).operand_type;
                }
            }
        }

        if (lineData.syntax_error[0] != '\0')
        { /*if error occurs while parsing the instruction line skip everything until the end*/
        }
        else if (firstOp == empty_op)
        { /*if the first operand is empty*/

            if (place != hlt && place != rts)
            {
                ERROR_WITH_ARG("missing operands for %s instruction.\n", word);
            }
        }
        else if (secondOp == empty_op)
        { /*if the second operand is empty*/
            if ((place >= mov && place <= sub) || place == lea)
            {
                ERROR_WITH_ARG("missing operands for %s instruction.\n", word);
            }
            else if (place == hlt || place == rts)
            {
                ERROR_WITH_ARG("too many operands for %s instruction.\n", word);
            }
            else if (firstOp == number_op || (firstOp == label_op && lineData.line_options.instruction.operands->constantFlag == 1))
            {
                if (place != prn)
                {
                    ERROR_WITH_ARG("illegal destination operand for %s instruction.\n", word);
                }
            }
            else if (firstOp == array_op)
            {
                if (place == jsr || place == bne || place == jmp)
                {
                    ERROR_WITH_ARG("illegal destination operand for %s instruction.\n", word);
                }
            }
        }
        else
        { /*if both operands exists*/
            if (place >= not && place != lea)
            {
                ERROR_WITH_ARG("too many operands for %s instruction.\n", word);
            }
            else if ((firstOp == number_op || firstOp == register_op || (firstOp == label_op && IS_CONSTANT(0))) && place == lea)
            {
                ERROR("illegal source operand for lea instruction.\n");
            }
            else if ((secondOp == number_op || (secondOp == label_op && IS_CONSTANT(1))) && place != cmp)
            {
                ERROR_WITH_ARG("illegal destination operand for %s instruction.\n", word);
            }
        }
    }
    else
    { /*if the argument is not a directive, instruction or .define*/
        ERROR("undefined argument.\n");
    }

    free(word);
    free(tokens);
    return lineData; /*return stored data either it is legal or have an error*/
}

void parse_string(char **tokens, syntax *lineData, int wordsCount, int tokenIndex)
{
    char *start = NULL;
    size_t stringLength;

    if (*tokens[tokenIndex] != '"')
    { /*check if the first char is a double quote*/
        ERROR_PTR("illegal argument. First char must be a double quote.\n");
    }
    else if (wordsCount - 1 == tokenIndex)
    { /*check if the opening double quote is the last char in the line*/
        ERROR_PTR("missing closing double quote.\n");
    }
    else if (*tokens[wordsCount - 1] != '"')
    { /*check if the last char is a closing double quote*/
        ERROR_PTR("missing closing double quote or extra text/arguments after closing double quote. Last char must be a double quote.\n");
    }
    else
    { /*if everything is ok, store the string data*/
        start = tokens[tokenIndex] + 1;
        stringLength = tokens[wordsCount - 1] - start;
        DIRECTION_PTR.string = my_strdup(start, stringLength);
        if (DIRECTION_PTR.string == NULL && stringLength != 0)
            ERROR_MEMORY_PTR; /*if the string is zero length, then it is not a memory allocation error*/
    }
    return;
}

void parse_data(char **tokens, syntax *lineData, int wordsCount, int tokenIndex)
{
    int i = 0, j = tokenIndex, dataCount, tempNum; /*initialize variables*/
    char *tempToken = NULL;
    dataCount = count_data_tokens(tokens, wordsCount, lineData, tokenIndex); /*count the number of data arguments and check illegal construction*/
    if (dataCount != -1)
    {                                                                            /*if the data arguments are legal*/
        DIRECTION_PTR.data_array.data = malloc(dataCount * sizeof(struct data)); /*allocate memory for the exact amount of expected data arguments*/
        if (!DIRECTION_PTR.data_array.data)
            ERROR_MEMORY_PTR; /*allocation failed*/
        else
        {
            DIRECTION_PTR.data_array.dataCount = dataCount; /*store the number of data arguments*/
            while (i < dataCount)
            { /*parse the data arguments*/
                if (*tokens[j] == ',')
                { /*if the token is a comma, skip it*/
                    j++;
                }
                else
                {                                       /*if the token is not a comma, then it is a data argument that we need to check*/
                    tempToken = store_token(tokens, j); /*store the token as a string*/
                    if (!tempToken)
                    { /*if memory allocation failed*/
                        ERROR_MEMORY_PTR;
                        break;
                    }
                    else if (is_num(tempToken))
                    { /*if the token is a number, store it as a number*/
                        tempNum = atoi(tempToken);
                        CHECK_NUMBER_RANGE(tempNum); /*check if the number is in the range of numbers that 14-bit CPU can operate with*/
                        DIRECTION_PTR.data_array.data[i].data_type = number_data;
                        DIRECTION_PTR.data_array.data[i].data_options.number = tempNum;
                    }
                    else if (valid_label(tempToken, lineData, data_store))
                    { /*if the token is a label, store it as a label*/
                        DIRECTION_PTR.data_array.data[i].data_type = def_label_data;
                        DIRECTION_PTR.data_array.data[i].data_options.def_label = my_strdup(tempToken, strlen(tempToken));
                        if (DIRECTION_PTR.data_array.data[i].data_options.def_label == NULL)
                            ERROR_MEMORY_PTR;
                    }

                    if (lineData->syntax_error[0] != '\0')
                    { /*if argument is not a number or a label, error*/
                        if (tempToken)
                            free(tempToken);
                        break;
                    }
                    i++; /*move to the next data argument if current argument stored successfully*/
                    j++;
                    free(tempToken);
                }
            }
        }
    }
    return;
}

void parse_label(char **tokens, syntax *lineData, int count)
{
    char *tempLabel = NULL;

    if (is_special_symbol(*tokens[0]))
    { /*check if the first word is a special symbol*/
        ERROR_PTR("illegal symbol at the start of the line.\n");
    }
    else if (count == 1)
    { /*check if there is only one word in the line, then it is not a label for sure*/
        return;
    }
    else if (*tokens[1] != ':')
    { /*if the second token is not a colon, we know there is no label*/
        return;
    }
    else if (isspace((unsigned char)*(tokens[1] - 1)))
    { /*legality of label construction check*/
        ERROR_PTR("illegal space between the colon and the label.\n");
    }
    else if (!isspace((unsigned char)*(tokens[1] + 1)))
    {
        ERROR_PTR("must be space between the label and next argument.\n");
    }
    else
    {
        tempLabel = store_token(tokens, 0); /*store the label as a token*/
        if (!tempLabel)
            ERROR_MEMORY_PTR;
        else if (!valid_label(tempLabel, lineData, declaration))
        { /*check if the label is a legal label*/
        }
        else if (count == 2)
        { /*label connot be alone*/
            ERROR_PTR("label without arguments.\n");
        }
        else if (is_special_symbol(*tokens[2]))
        { /*after label must be legal argument*/
            ERROR_PTR("illegal symbol after the label.\n");
        }
        else
        {
            lineData->label = my_strdup(tempLabel, strlen(tempLabel)); /*store the label in the syntax tree*/
            if (lineData->label == NULL)
                ERROR_MEMORY_PTR;
        }
    }

    if (tempLabel)
        free(tempLabel); /*free the label token*/
    return;
}

void parse_def(char **tokens, syntax *lineData, int wordsCount)
{
    char *key = NULL, *value = NULL;
    int intValue;

    if (is_special_symbol(*tokens[KEY_INDEX]))
    {
        if (*tokens[KEY_INDEX] == '=')
        { /*if the first word is '=' then there is no key for the constant*/
            ERROR_PTR("empty constant definition name. Must be <key> before =.\n");
        }
        else
        {
            ERROR_PTR("illegal symbol at the start of the constant definition name.\n");
        }
    }
    else
    { /*store the definition for the constant and check for errors*/
        key = store_token(tokens, KEY_INDEX);
        if (!key)
        {
            ERROR_MEMORY_PTR;
        }
        else if (!valid_label(key, lineData, declaration))
        {
        }
        else if (wordsCount == 2)
        {
            ERROR_PTR("declared constant name without defining the value. Must be '.define <key> = <value>'.\n");
        }
        else if (*tokens[2] != '=')
        {
            ERROR_PTR("missing '=' while defining a constant. Must be '.define <key> = <value>, the '=' is between the key and the value.\n");
        }
        else if (wordsCount == 3)
        {
            ERROR_PTR("missing value for a constant. Must be number <value> after '='.\n");
        }
    }

    if (lineData->syntax_error[0] != '\0')
    { /*if error occurs then free the key and return*/
        if (key)
            free(key);
        return;
    }

    value = store_token(tokens, VALUE_INDEX); /*store the value for the constant and check for errors*/
    if (!value)
    {
        ERROR_MEMORY_PTR;
    }
    else if (!is_num(value))
    { /*check if value is a legal number*/
        ERROR_PTR("value argument is not a number.\n");
    }
    else
    {
        intValue = atoi(value);      /*convert the string into real number if it is legal number*/
        CHECK_NUMBER_RANGE(intValue) /*check if the number is in the range of numbers that 14-bit CPU can operate with*/
        else
        { /*if everything is ok store the definition*/
            lineData->line_options.const_def.definition = my_strdup(key, strlen(key));
            if (lineData->line_options.const_def.definition == NULL)
                ERROR_MEMORY_PTR;
            else
            {
                lineData->line_options.const_def.number = intValue;
            }
        }
    }

    if (key)
        free(key); /*free the key and value allocated memory*/
    if (value)
        free(value);
    return; /*return either the stored data was an error or the definition*/
}

int valid_label(char *word, syntax *lineData, int checkFlag)
{
    int i;

    if (strlen(word) > MAX_LABEL_LENGTH)
    { /*check if the label is too long*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("label definition name is too long. Must be no longer than 31 characters.\n");
            break;
        case data_store:
            ERROR_PTR("label is too long. Can`t store into data label longer than 31 characters.\n");
            break;
        case op:
            ERROR_PTR("label is too long. Can`t use label longer than 31 characters as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("label is too long. Can`t use label longer than 31 characters as an index of array operand.\n");
            break;
        }
    }
    else if (trie_operation(&macrosRoot, word, &i, search))
    { /*check if the label is a macro name*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as a macro name.\n");
            break;
        case data_store:
            ERROR_PTR("you can`t store macro into data.\n");
            break;
        case op:
            ERROR_PTR("can`t use macro name as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("can`t use macro name as an index of array operand.\n");
            break;
        }
    }
    else if (trie_operation(&registersRoot, word, &i, search))
    { /*check if the label is a register name*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as a register.\n");
            break;
        case data_store:
            ERROR_PTR("you can`t store register into data.\n");
            break;
        case op:
            break;
        case array_index:
            ERROR_PTR("can`t use register name as an index of array operand.\n");
            break;
        }
    }
    else if (trie_operation(&instructionsRoot, word, &i, search))
    { /*check if the label is an instruction name*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as an instruction name.\n");
            break;
        case data_store:
            ERROR_PTR("you can`t store instruction command into data.\n");
            break;
        case op:
            ERROR_PTR("can`t use instruction command as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("can`t use instruction command as an index of array operand.\n");
            break;
        }
    }
    else if (trie_operation(&directionsRoot, word, &i, search))
    { /*check if the label is a direction name*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as a direction name.\n");
            break;
        case data_store:
            ERROR_PTR("you can`t store direction into data.\n");
            break;
        case op:
            ERROR_PTR("can`t use direction name as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("can`t use direction name as an index of array operand.\n");
            break;
        }
    }
    else if (strcmp(word, ".define") == 0)
    { /*check if the label is a constant definition command*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as a constant definition command.\n");
            break;
        case data_store:
            ERROR_PTR("can`t store data label as a constant definition command.\n");
            break;
        case op:
            ERROR_PTR("can`t use constant definition command as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("can`t define index label as a constant definition command.\n");
            break;
        }
    }
    else if (strcmp(word, "mcr") == 0 || strcmp(word, "endmcr") == 0)
    { /*check if the label is a macro command*/
        switch (checkFlag)
        {
        case declaration:
            ERROR_PTR("can`t define label as a macro command.\n");
            break;
        case data_store:
            ERROR_PTR("you can`t store macro command into data.\n");
            break;
        case op:
            ERROR_PTR("can`t use macro command as an operand.\n");
            break;
        case array_index:
            ERROR_PTR("can`t use macro command as an index of array operand.\n");
            break;
        }
    }
    else if (!isalpha(word[0]))
    { /*check if the label starts with a letter*/
        ERROR_PTR("illegal name for label. Must start with an alphabetical letter.\n");
    }
    else
    { /*check if the label contains only letters and digits*/
        for (i = 1; word[i] != '\0'; i++)
        {
            if (!isalpha(word[i]) && !isdigit(word[i]))
            {
                if (checkFlag == data_store)
                {
                    ERROR_PTR("can`t store label with illegal symbols into data, letters and digits allowed only.\n");
                }
                else
                {
                    ERROR_PTR("illegal symbols in label name. letters and digits allowed only.\n");
                }
                break;
            }
        }
    }

    if (lineData->syntax_error[0] != '\0')
    { /*if error occurs then return 0*/
        return 0;
    }

    return 1; /*label is legal*/
}

char **pointersToLine(char *line, int *count, syntax *lineData)
{
    char **tokens = NULL;
    char *current = line; /*pointer for current position in the line*/
    int in_word = 0;
    int capacity = 0;
    *count = 0; /*initialize the count of tokens*/

    while (*current != '\0' && isspace((unsigned char)*current))
        current++; /*skip spaces at the start of the line*/

    while (*current != '\0')
    { /*while not the end of the line*/
        if (is_special_symbol(*current))
        { /*if the current symbol is a special symbol then set a pointer to its position in the line*/
            if (*count >= capacity)
            {
                capacity = capacity > 0 ? (capacity + 1) : MEMORY_CHUNK; /*if the count of tokens is bigger than the capacity then reallocate memory*/
                tokens = realloc(tokens, capacity * sizeof(char *));
                if (!tokens)
                    ERROR_MEMORY_PTR;
            }
            tokens[(*count)++] = current; /*set position*/
            in_word = 0;                  /*set to zero so wo know that next char will be the start of the word*/
        }
        else if (!isspace((unsigned char)*current))
        { /*if the current symbol is not a space*/
            if (!in_word)
            { /*if we are not on the word that we already set a pointer to its start*/

                if (*count >= capacity)
                {
                    capacity = capacity > 0 ? (capacity + 1) : MEMORY_CHUNK;
                    tokens = realloc(tokens, capacity * sizeof(char *));
                    if (!tokens)
                        ERROR_MEMORY_PTR;
                }
                tokens[(*count)++] = current;
                in_word = 1; /*set in_word to 1 to indicate that we already set a pointer to this word*/
            }
        }
        else
        {
            in_word = 0; /*a space or not a symbol , we finished to set a pointer to previous word*/
        }
        current++; /*next char in the line*/
    }

    if (*count < capacity)
    { /*reallocate memory for the exact amount of tokens*/
        tokens = realloc(tokens, (*count) * sizeof(char *));
        if (!tokens)
            ERROR_MEMORY_PTR;
    }

    return tokens;
}

void parse_operands(char **tokens, syntax *lineData, int wordsCount, int *tokenIndex, int operandIndex)
{

    if (wordsCount <= *tokenIndex && operandIndex == 1)
    { /*if there are no more arguments for the instruction*/
        OPERAND_PTR(1).operand_type = empty_op;
    }
    else if (parse_register_op(tokens, lineData, tokenIndex, operandIndex))
    { /*check if the operand is a register*/
    }
    else if (*tokens[*tokenIndex] == '#')
    { /*check if the operand is a number or a label*/
        if (wordsCount == *tokenIndex + 1)
        {
            ERROR_PTR("missing operand after the # symbol.\n");
        }
        else if (isspace((unsigned char)*(tokens[*tokenIndex] + 1)))
        {
            ERROR_PTR("illegal space between the # symbol and the operand argument.\n");
        }
        else
        {
            (*tokenIndex)++;
            parse_num_or_const_op(tokens, lineData, tokenIndex, wordsCount, operandIndex);
        }
    }
    else
    { /*check if the operand is a label*/
        parse_label_op(tokens, lineData, tokenIndex, wordsCount, operandIndex);
    }

    (*tokenIndex)++;
    if (wordsCount > *tokenIndex && lineData->syntax_error[0] == '\0')
    { /*check if there are more arguments for the instruction and no errors until now*/
        if (operandIndex == 0)
        {
            if (*tokens[*tokenIndex] != ',')
            { /*check if there is a comma after the first operand*/
                ERROR_PTR("expected comma after first operand if there are more arguments to the instruction.\n");
            }
        }
        else
        {
            ERROR_PTR("illegal text after the operands for the instruction.\n");
        }
    }
    return;
}

void free_syntax(syntax *lineData)
{
    int i;
    free(lineData->label); /*free the label*/
    switch (lineData->line_type)
    {
    case directive_line: /*free the directive line data*/
        switch (lineData->line_options.directive.direction_type)
        {
        case data_direct:
            for (i = 0; i < DIRECTION_PTR.data_array.dataCount; i++)
            {
                if (DIRECTION_PTR.data_array.data[i].data_type == def_label_data)
                {
                    free(DIRECTION_PTR.data_array.data[i].data_options.def_label);
                }
            }
            free(DIRECTION_PTR.data_array.data);
            break;
        case string_direct:
            free(DIRECTION_PTR.string);
            break;
        case entry_direct:
            free(DIRECTION_PTR.ent_or_ext_label);
            break;
        case external_direct:
            free(DIRECTION_PTR.ent_or_ext_label);
            break;
        }
        break;
    case instruction_line: /*free the instruction line data*/
        for (i = 0; i < 2; i++)
        {
            switch (OPERAND_PTR(i).operand_type)
            {
            case label_op:
                free(OPERAND_PTR(i).operand_options.label_operand);
                break;
            case array_op:
                free(OPERAND_PTR(i).operand_options.array_operand.array_label);
                if (OPERAND_PTR(i).operand_options.array_operand.array_type == array_label)
                {
                    free(OPERAND_PTR(i).operand_options.array_operand.index_type.label_index);
                }
                break;
            default:
                break;
            }
        }
        break;
    case const_def_line: /*free the constant definition line data*/
        free(lineData->line_options.const_def.definition);
        break;
    default:
        break;
    }
    lineData->label = NULL;
}
