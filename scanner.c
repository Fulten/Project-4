// Name: Robert Reinholdt Date: 9/29/2024


#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <stdlib.h>

#include "scanner.h"
#include "token.h"
#include "toFSALookupValue.h"

#define STATE_INITIAL 0

typedef struct tokenStruct token;

// enumerated tokenIDs
enum tokenID 
{IDENT_tk, NUM_tk, KW_tk, BG_tk, END_tk, WHILE_tk, UNTIL_tk, DONE_tk, GATE_tk, EXIT_tk, CIN_tk, COUT_tk,
 TAPE_tk, PORT_tk, IF_tk, THEN_tk, ELSE_tk, SET_tk, FUNC_tk, OP_tk, EOF_tk, ERR_tk, DELIM_tk, KWIDENT_tk};

// descriptive names of tokens aligned with enumerated values
char* tokenNames[] = 
{"identifier", "number", "keyword", "begin", "end", "while", "until", "done", "gateway", "exit", "cin", "cout", 
"tape", "portal", "if", "then", "else", "set", "func", "operator", "end of file", "scanner error", "delimiter", "keyword identifier"};

int FSATable[][27] = 
//                  0-9    A-Z    a-z      _       $       =       <       >       .       :       +       -       *       /       ^       (       )       ,       {       }       ;       [       ]       |       &       WS      #
/*startState*/ {{    3,     1,     1,  -1000,      1,      4,      2,      2,      7,      4,      2,      2,      2,      2,      2,     10,     10,     10,     10,     10,      2,     10,     10,      5,      6,      0,      9},
                {    1,     1,     1,      1,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001,   1001},
                { 2001,  2001,  2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001},
                {    3,  3001,  3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001,   3001},
                { 2001,  2001,  2001,   2001,   2001,      2,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001,   2001},
                {-5001, -5001, -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,  -5001,      2,  -5001,  -5001,  -5001},
                {-6001, -6001, -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,  -6001,      2,  -6001,  -6001},
                { 7001,  7001,  7001,   7001,   7001,   7001,   7001,   7001,      8,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001,   7001},
                {-8001, -8001, -8001,  -8001,  -8001,  -8001,  -8001,  -8001,      2,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001,  -8001},
                {-9001, -9001, -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,  -9001,   9001},
                { 10001, 10001, 10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001,  10001}};

// 1 Identifiers        1001
//   - keywords        10**: filtered after initial pass for Identifiers
// 2 single Operators   2001
// 3 Integers           3001
// 4 compound equals operators
// 5 double pipe
// 6 double ampersand
// 7 single dot
// 8 triple dot cont.
// 9 hashes for commenting out data
// 10 deliniators

// Comments: filtered by the read step, Denoted by ##

int nextState;

FILE* filePtr;
char fileBuffer[512] = {0};
int lineCount = 0;
int characterCount = 0;

// flags
int fileOpen = 0;

// returns the textual name for a given token id
char* getTokenName(int tokId) {
    return tokenNames[tokId];
}

// converts two integers line and character into line.char format as a float
char* formatLocation(int line, int character) {
    char* location = malloc(sizeof(char)*40);
    sprintf(location, "%d.%d", line, character);
    return location;
}

// sets where the scanner will read in data from
int scannerSetData(char* fileName) {
    // open input stream
    filePtr = fopen(fileName, "r");
		// if the input file doesn't exist, print an error, and exit
	if (!filePtr) {
		printf("ERROR: file \"%s\" not found.\n", fileName);
		return EXIT_FAILURE;
	}
    // set flag
    fileOpen = 1;
    // read the first line of data
	fgets(fileBuffer, 512, filePtr);
    lineCount++;

    return EXIT_SUCCESS;
}

// prematurely closes the input file stream
void scannerCloseData() {
    // close inputstream if its been opened
    if (fileOpen) {
        fclose(filePtr);
    }
}

// translates an error code into an error message
int isErrorState(int state) {
    // return false if there is no error
    if (state >= 0) {
        return 0;
    } 

    // -1 is reserved for unfilled FSA table entries
    if (state == -1) {
        printf("SCANNER ERROR[DEV]: unfilled FSA table entry\n");
    }

    // -1000 refers only to the instance of an underscore as a leading character
    if (state == -1000) {
        printf("SCANNER ERROR: identifiers cannot begin with underscore\"_\" character\n");
    }

    if (state == -5001) {
        printf("SCANNER ERROR: the pipe character \"|\" is only valid in pairs such as \"||\"\n");
    }

    if (state == -6001) {
        printf("SCANNER ERROR: the ampersand character \"&\" is only valid in pairs such as \"&&\"\n");
    }

    if (state == -8001) {
        printf("SCANNER ERROR: the dot character \".\" is only valid in singles and triplets such as \".\" and \"...\"\n");
    }

    if (state == -9001) {
        printf("SCANNER ERROR: the hash character \"#\" is only valid in pairs such as \"##\"\n");
    }

    return 1;
}

// checks if a supplied identifier is a keyword, if not returns IDENT_tk
int getKeyWord(char tokenInstanceBuffer[64]) {
    // note due to how strcmp returns, we need the negation of it to test equality
    if (!strcmp(tokenInstanceBuffer, "begin")) {
        return BG_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "end")) {
        return END_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "while")) {
        return WHILE_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "until")) {
        return UNTIL_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "done")) {
        return DONE_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "gateway")) {
        return GATE_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "exit")) {
        return EXIT_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "cin")) {
        return CIN_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "cout")) {
        return COUT_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "tape")) {
        return TAPE_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "portal")) {
        return PORT_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "if")) {
        return IF_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "then")) {
        return THEN_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "else")) {
        return ELSE_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "identifier")) {
        return KWIDENT_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "set")) {
        return SET_tk;
    }
    if (!strcmp(tokenInstanceBuffer, "func")) {
        return FUNC_tk;
    }

    return IDENT_tk;
}

// driver function
token* createEmptyTk() { 
    token* tok = malloc(sizeof(token));
    tok->tokId = -1;
    tok->tokenInstance = NULL;
    tok->location = NULL;

    // null child pointers
    tok->child1 = NULL;
    tok->child2 = NULL;
    tok->child3 = NULL;
    tok->child4 = NULL;
    tok->child5 = NULL;
    tok->child6 = NULL;
    tok->child7 = NULL;
    tok->child8 = NULL;
    tok->child9 = NULL;

    return tok;
}
// Note tokenInstance will only be NULL for ERR_tk or EOF_tk
token* scanner() {
    token* tok = createEmptyTk();
    char tokenInstanceBuffer[64] = {0};
    int state = STATE_INITIAL;
    char currentChar;
    char* location;

    // can't read data if the file hasn't been opened
    if (!fileOpen) {
        printf("Error Scanner: inputfile not open\n");
        tok->tokId = ERR_tk;
        tok->tokenInstance = NULL;
        tok->location = "0.0";
        return tok;
    }

    for (;;) {
        // convert character to FSA table entry
        currentChar = fileBuffer[characterCount];
        int c = toFSALookupValue(currentChar);
        location = formatLocation(lineCount, characterCount);

        if (characterCount == 512) {
            printf("Error Scanner: buffer overflow\n");
            tok->tokId = ERR_tk;
            tok->tokenInstance = NULL;
            tok->location = location;
            break;
        }

        // a negative return value means an unknown character
        if (c < 0) {
            printf("SCANNER ERROR: invalid character %d at \n", fileBuffer[characterCount]);
            tok->tokId = ERR_tk;
            tok->tokenInstance = NULL;
            tok->location = location;
            break;
        }

        state = FSATable[state][c];

        // if error state returns positive
        if (isErrorState(state)) {
            tok->tokId = ERR_tk;
            tok->tokenInstance = NULL;
            tok->location = location;
            break;
        }

        // check for end state of tokens
        //========================================================
        int stateBracket = state / 1000;
        if (stateBracket == 1) {
            // identifier token
            if (state % 1000 == 1) {
                // check if the identifier is a key word else its an identifier token
                tok->tokId = getKeyWord(tokenInstanceBuffer);
                tok->tokenInstance = malloc(sizeof(char) * 64);
                strcpy(tok->tokenInstance, tokenInstanceBuffer);
                tok->location = location;
                break;
            }
        }
        if (stateBracket == 2) {
            // single operator token
            if (state % 1000 == 1) {
                tok->tokId = OP_tk;
                tok->tokenInstance = malloc(sizeof(char) * 64);
                strcpy(tok->tokenInstance, tokenInstanceBuffer);
                tok->location = location;
                break;
            }
        }
        if (stateBracket == 3) {
            // number token
            if (state % 1000 == 1) {
                tok->tokId = NUM_tk;
                tok->tokenInstance = malloc(sizeof(char) * 64);
                strcpy(tok->tokenInstance, tokenInstanceBuffer);
                tok->location = location;
                break;
            }
        }
        if (stateBracket == 7) {
            // single dot token
            if (state % 1000 == 1) {
                tok->tokId = OP_tk;
                tok->tokenInstance = malloc(sizeof(char) * 64);
                strcpy(tok->tokenInstance, tokenInstanceBuffer);
                tok->location = location;
                break;
            }
        }
        if (stateBracket == 9) {
            // comment
            if (state % 1000 == 1) {
                lineCount++;
                characterCount = 0;
                // if we reached the eof 
                if(feof(filePtr)) {
                    tok->tokId = EOF_tk;
                    tok->tokenInstance = NULL;
                    tok->location = formatLocation(lineCount, characterCount);
                    break;
                }
                // get the next line
                memset(fileBuffer, 0, sizeof(fileBuffer));
	            fgets(fileBuffer, 512, filePtr);

                // reset the state to initial so we can fetch the next token
                state = STATE_INITIAL;
                memset(tokenInstanceBuffer, 0, sizeof(tokenInstanceBuffer));

                continue;
            }
        }
        if (stateBracket == 10) {
            // deliminator token
            if (state % 1000 == 1) {
                tok->tokId = DELIM_tk;
                tok->tokenInstance = (char*)malloc(sizeof(char) * 64);
                strcpy(tok->tokenInstance, tokenInstanceBuffer);
                tok->location = location;
                break;
            }
        }            
        //========================================================

        // append the current char to the instance buffer
        int i;
        if (c != 25) {
            for (i = 0; i < 64; i++) {
                if (tokenInstanceBuffer[i] == 0) {
                    tokenInstanceBuffer[i] = currentChar;
                    break;
                }
            }
        }

        characterCount++;

        // check if we're at the end of the line
        if (currentChar == 0) {
            lineCount++;
            characterCount = 0;
            // if we reached the eof 
            if(feof(filePtr)) {
                tok->tokId = EOF_tk;
                tok->tokenInstance = NULL;
                tok->location = formatLocation(lineCount, characterCount);
                break;
            }

            // get the next line
            memset(fileBuffer, 0, sizeof(fileBuffer));
	        fgets(fileBuffer, 512, filePtr);
        }
    }
    return tok;
}

// tests the scanner functionality
int testScanner() {
    token* nextToken = scanner();
    // while not at file end or in an error state
    // TODO break up line and character count
    // nevermind, extracting the floating point value of a float is a futile task

    while (nextToken->tokId != EOF_tk && nextToken->tokId != ERR_tk) {
        if (nextToken->tokenInstance == NULL) {
            printf("Token: %s, location: %s\n", tokenNames[nextToken->tokId], nextToken->location);
        }
        else {
            printf("Token: %s, token Instance: %s, location: %s\n", tokenNames[nextToken->tokId], nextToken->tokenInstance, nextToken->location);
            free(nextToken->tokenInstance);
        }
        nextToken = scanner();
    }
    
    if (nextToken->tokId == EOF_tk) {
        printf("Token: %s, location: %s\n", tokenNames[nextToken->tokId], nextToken->location);
        return EXIT_SUCCESS;
    }

    // print an error message if the scanner returns an error token
    if (nextToken->tokId == ERR_tk) {
        printf("Scanner Error occured at location: %s\n", nextToken->location);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}