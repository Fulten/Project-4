// Name: Robert Reinholdt Date: 12/4/2024

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "token.h"

#define STACKSIZE 128

typedef struct tokenStruct token;

enum tokenID 
{IDENT_tk, NUM_tk, KW_tk, BG_tk, END_tk, WHILE_tk, UNTIL_tk, DONE_tk, GATE_tk, EXIT_tk, CIN_tk, COUT_tk,
 TAPE_tk, PORT_tk, IF_tk, THEN_tk, ELSE_tk, SET_tk, FUNC_tk, OP_tk, EOF_tk, ERR_tk, DELIM_tk, KWIDENT_tk};


// private functions
static void push(char* str);
static void pop();
static int find(char* str);
static void variables(token* node);
static void bodyStatments(token* node);

// stack for storing variables in use
static char* stack[STACKSIZE];
static int stackPosition = -1;

// keep track of each loop in the program to prevent collisions
static int loopCount = 0;

// store info for debugging
static int tkLine = 0;
static int tkChar = 0;

static int varCount = 0;

static FILE* filePtr;

void compiler(token* root, char* fileName) {
    char compiledFileName[512];
    if (root) {
        // begin <vars> <block> end
        // this should never happen as it's verified multiple times, but caution is usally not a bad idea
        if (strcmp(root->tokenInstance, "<program>") != 0) {
            printf("COMPILER ERROR: Passed an invalid parse tree, root node should be <program>\n");
            exit(1);
        }

        // append .asm to filename
        sprintf(compiledFileName, "%s.asm", fileName);
        // and open the file
        filePtr = fopen(compiledFileName, "w");

        // first the globals
        variables(root->child2); // <vars>
        // then the body statments
        bodyStatments(root->child3); // <block>

        // print the stop command
        fprintf(filePtr, "STOP\n");

        // close the file
		fclose(filePtr);
    }
    else {
        printf("WARNING: compiler was passed an empty file.");
        exit(1);
    }
}

// no code generation
// empty | identifier Identifier := Integer ; <vars>
static void variables(token* node) {
    // the Identifier will always occupie child2
    // if there is no node in child2 then we are at the end of the list, return
    if (node != NULL && strcmp(node->tokenInstance, "<vars>") == 0) {

        // the identifier's name
        char* tkInstance = node->child2->tokenInstance;
        // identifiers value
        int tkValue = atoi(node->child4->tokenInstance);
        // if it already exists in the stack, then its a redefinition
        if (find(tkInstance) >= 0) {
            printf("STATIC SEMANTICS ERROR: redefinition of variable at line.char: %s\n", node->child2->location);
            exit(1);
        }
        
        loopCount++;
        printf("%d %d", loopCount, tkValue);


        push(tkInstance);
        varCount++;

        // next in the line
        variables(node->child6);
    }
}

static void bodyStatments(token* node) {
    // <block> will always occupy child1
    // <vars> means a variable definition
    // a tokId of IDENT_tk means a variable is being refrenced
    if (node) {
        // we have a var being defined
        if (strcmp(node->tokenInstance, "<vars>") == 0) {
            // pass it to the node function
            variables(node);
            return;
        }

        // store the current varCount in case we need it
        int lastVarCount = varCount;
        // if we're at the start of a block
        if (strcmp(node->tokenInstance, "<block>") == 0) {
            // set the varCount to zero for the current block
            varCount = 0;
        }

        // if tokId is IDENT_tk then we got an identifier being refrenced
        if (node->tokId == IDENT_tk) {
            // if a we cannot find the variable in the stack, then its undefined
            if (find(node->tokenInstance) < 0) {
                printf("STATIC SEMANTICS ERROR: undefined variable: %s line.char: %s\n", node->tokenInstance, node->location);
                exit(1);
            }
        }

        // recursivly go through each node
        if(node->child1) {
            bodyStatments(node->child1);
        }
        if(node->child2) {
            bodyStatments(node->child2);
        }
        if(node->child3) {
            bodyStatments(node->child3);
        }
        if(node->child4) {
            bodyStatments(node->child4);
        }
        if(node->child5) {
            bodyStatments(node->child5);
        }
        if(node->child6) {
            bodyStatments(node->child6);
        }
        if(node->child7) {
            bodyStatments(node->child7);
        }
        if(node->child8) {
            bodyStatments(node->child8);
        }
        if(node->child9) {
            bodyStatments(node->child9);
        }

        // if we're at the end of a block
        if (strcmp(node->tokenInstance, "<block>") == 0) {
            // pop off all the variables from the block we're exiting
            int i;
            for (i = 0; i < varCount; i++) {
                pop();
            }
            // restore the varCount to what it was before
            varCount = lastVarCount;
        }
    }
}

// adds a token to the stack
static void push(char* str) {
    stackPosition++;

    // if we're above our maximum stack size, output an error
    if (stackPosition >= STACKSIZE) {
		printf("STATIC SEMANTICS ERROR: STACK OVERFLOW failed to insert value \"%s\" onto the stack. Token at line: %d, char: %d\n", str, tkLine, tkChar);
        exit(1);
    }

    // else save the string to the stack
    stack[stackPosition] = malloc(sizeof(char) * 64);
    strcpy(stack[stackPosition], str);
}

// consumes a token from the stack
static void pop() {
    // stack is already empty, output error
    if (stackPosition < 0) {
		printf("STATIC SEMANTICS ERROR: Attempted to deallocate an empty stack. Token at line: %d, char: %d\n", tkLine, tkChar);
        exit(1);
    }

    // free the stack entry
    free(stack[stackPosition]);
    stackPosition--;
}

// returns the distance from the top of the stack 0 being the top, or a -1 if not found
static int find(char* str) {
    
    if (str == NULL) {
        printf("STATIC SEMANTICS ERROR: NULL value passed to find\n");
        exit(1);
    }

    // stack is empty, 
    if (stackPosition < 0) {
        return -1;
    }

    int i;

    for (i = 0; stackPosition - i >= 0; i++) {
        // calculate from the top
        int index = stackPosition - i;
        if (strcmp(str, stack[index]) == 0) {
            // we've found out match
            return i;
        }
    }

    // we found no matches in stack
    return -1;
}


