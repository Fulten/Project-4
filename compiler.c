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
static int getTempVar();
static void freeTempVar(int tempVar);

// parse tree
static void vars(token* node);
static void block(token* node);
static void stats(token* node);
static void mstat(token* node);

static void stat(token* node);
static void cin(token* node);
static void cout(token* node);

static void expr(token* node);
static void exprPrime(token* node);
static void N(token* node);
static void NPrime(token* node);
static void A(token* node);
static void APrime(token* node);
static void M(token* node);
static void R(token* node);

static void RO(token* node);
static void ifTerm(token* node);
static void elseTerm(token* node);
static void loop1(token* node);
static void loop2(token* node);
static void assign(token* node);
static void label(token* node);
static void gotoTerm(token* node);

// stack for storing variables in use
static char* stack[STACKSIZE];
static int stackPosition = -1;

// keep track of each loop in the program to prevent collisions
static int conditional = 0;

// information for temporary variables
// -1 means uninitilized, 0 means free, 1 means in use
int tempVarsInUse[STACKSIZE];

// store info for debugging
static int tkLine = 0;
static int tkChar = 0;

static int varCount = 0;

static FILE* filePtr;

// code gen, defines compiler variables and STOP statement
// begin <vars> <block> end
// c1    c2     c3      c4
void compiler(token* root, char* fileName) {
    char compiledFileName[512];
    memset(tempVarsInUse, -1, sizeof(tempVarsInUse));
    if (root) {
        // this should never happen as it's verified multiple times, but caution is usally not a bad idea
        if (strcmp(root->tokenInstance, "<program>") != 0) {
            printf("COMPILER ERROR: Passed an invalid parse tree, root node should be <program>\n");
            exit(1);
        }

        // append .asm to filename
        sprintf(compiledFileName, "%s.asm", fileName);
        // and open the file
        filePtr = fopen(compiledFileName, "w");

        vars(root->child2); // <vars>
        block(root->child3); // <block>

        // print the stop command
        fprintf(filePtr, "STOP\n");
        // temp variables used to store data
        int i = 0;
        while(tempVarsInUse[i] > -1 && i < STACKSIZE) {
            fprintf(filePtr, "_t%d 0\n", i);
            i++;
        }

        printf("output file: %s, ", compiledFileName);

        // close the file
		fclose(filePtr);
    }
    else {
        printf("WARNING: compiler was passed an empty file.");
        exit(1);
    }
}

// code gen, puts variables onto the stack
// empty | identifier Identifier := Integer ;  <vars>
//       | c1         c2         c3 c4      c5 c6
static void vars(token* node) {
    // the Identifier will always occupie child2
    // if there is no node in child2 then we are at the end of the list, return
    if (node != NULL && strcmp(node->tokenInstance, "<vars>") == 0) {
        // the identifier's name
        char* tkInstance = node->child2->tokenInstance;
        // identifiers value
        int tkValue = atoi(node->child4->tokenInstance);
        // if it already exists in the stack, then its a redefinition
        if (find(tkInstance) >= 0) {
            printf("COMPILER: how did we get here, redefinition after staticSem Check line.char: %s\n", node->child2->location);
            exit(1);
        }
        
        push(tkInstance);
        varCount++;

        // load variable into ACC
        fprintf(filePtr, "LOAD %d\n", tkValue);
        // write the data onto the top of the stack
        fprintf(filePtr, "STACKW 0\n");

        // next in the line
        vars(node->child6);
    }
}

// no code gen, contains first a vars non terminal then a stats nonterminal
// {  <vars> <stats> }
// c1 c2     c3      c4
static void block(token* node) {
    // a tokId of IDENT_tk means a variable is being refrenced
    if (node) {
        // store the current varCount in case we need it
        int lastVarCount = varCount;
        // we're at the start of a block
        varCount = 0;
        
        vars(node->child2);
        stats(node->child3);

        // pop off all the variables from the block we're exiting
        int i;
        for (i = 0; i < varCount; i++) {
            pop();
        }
        // restore the varCount to what it was before
        varCount = lastVarCount;
        
    }
}

// <stat> <mStat>
// c1     c2
static void stats(token* node) {
    if (node) {
        stat(node->child1);
        mstat(node->child2);
    }
}

// no code gen, no nonterminals
// empty | <stat> <mStat>
//       | c1     c2
static void mstat(token* node) {
    if (node) {
        stat(node->child1);
        mstat(node->child2);
    }
}

// no code gen, we essentially only care about the contents of child1
// <in> ; | <out> ; | <block> | <if> ; | <loop1> ; | <loop2> ; | <assign> ; | <goto> ; | <label> ;
// c1   c2| c1    c2| c1      | c1   c2| c1      c2| c1      c2| c1       c2| c1     c2| c1      c2
static void stat(token* node) {
    if (node) {
        // cin
        if (!strcmp(node->child1->tokenInstance, "<in>")) {
            cin(node->child1);
        }
        // cout
        if (!strcmp(node->child1->tokenInstance, "<out>")) {
            cout(node->child1);
        }
        // block
        if (!strcmp(node->child1->tokenInstance, "<block>")) {
            block(node->child1);
        }
        // if
        if (!strcmp(node->child1->tokenInstance, "<ifTerm>")) {
            ifTerm(node->child1);
        }
        // loop1
        if (!strcmp(node->child1->tokenInstance, "<loop1>")) {
            loop1(node->child1);
        }
        // loop2
        if (!strcmp(node->child1->tokenInstance, "<loop2>")) {
            loop2(node->child1);
        }
        // set
        if (!strcmp(node->child1->tokenInstance, "<assign>")) {
            assign(node->child1);
        }
        // goto
        if (!strcmp(node->child1->tokenInstance, "<gotoTerm>")) {
            gotoTerm(node->child1);
        }
        // label
        if (!strcmp(node->child1->tokenInstance, "<label>")) {
            label(node->child1);
        }
    }
}

// code gen, loads input into a variable
// cin Identifier
// c1  c2
static void cin(token* node) {
    if (node) {
        int tempVar = getTempVar();

        // read input into buffer
        fprintf(filePtr, "READ _t%d\n", tempVar);
        // store that input into the ACC
        fprintf(filePtr, "LOAD _t%d\n", tempVar);

        freeTempVar(tempVar);

        // the hard part, put the ACC into the identifier
        int pos = find(node->child2->tokenInstance);

        fprintf(filePtr, "STACKW %d\n", pos);
    }
}

// code gen, outputs a variables data
// out <expr>
// c1  c2
static void cout(token* node) {
    if (node) {
        int tempVar = getTempVar();
        expr(node->child2);
        // the ACC should hold the evaluation of the expression
        // store the ACC into buff
        fprintf(filePtr, "STORE _t%d\n", tempVar);
        // write buff to output
        fprintf(filePtr, "WRITE _t%d\n", tempVar);
        freeTempVar(tempVar);
    }
}

// no code gen, no nonterminals
// <N> <exprPrime>
// c1  c2
static void expr(token* node) {
    if (node) {
        N(node->child1);
        exprPrime(node->child2);
    }
}

// code gen
// -  <expr> | empty
// c1 c2     |
static void exprPrime(token* node) {
    if (node) {
        // store the first number for later
        int num1 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num1);

        expr(node->child2);

        // store the second number
        int num2 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num2);

        // loads the first number back into the ACC
        fprintf(filePtr, "LOAD _t%d\n", num1);
        // do subtraction
        fprintf(filePtr, "SUB _t%d\n", num2);

        // release the temp vars
        freeTempVar(num1);
        freeTempVar(num2);

    }
}

// no code gen, no nonterminals
// <A> <NPrime>
// c1  c2
static void N(token* node) {
    if (node) {
        A(node->child1);
        NPrime(node->child2);
    }
}

// code gen
// + <A>  <NPrime> | * <A>  <NPrime> | empty
// c1 c2       | c1 c2       |
static void NPrime(token* node) {
    if (node) {
        // addition
        if (node->child1->tokId == OP_tk && *node->child1->tokenInstance == '+') {
            // store the first number for later
            int num1 = getTempVar();
            fprintf(filePtr, "STORE _t%d\n", num1);

            A(node->child2);

            // store the second number
            int num2 = getTempVar();
            fprintf(filePtr, "STORE _t%d\n", num2);

            // loads the first number back into the ACC
            fprintf(filePtr, "LOAD _t%d\n", num1);
            // do addition
            fprintf(filePtr, "ADD _t%d\n", num2);

            // release the temp vars
            freeTempVar(num1);
            freeTempVar(num2);

            NPrime(node->child3);
        }
        // multiplication
        else if (node->child1->tokId == OP_tk && *node->child1->tokenInstance == '*') {
            // store the first number for later
            int num1 = getTempVar();
            fprintf(filePtr, "STORE _t%d\n", num1);

            A(node->child2);

            // store the second number
            int num2 = getTempVar();
            fprintf(filePtr, "STORE _t%d\n", num2);

            // loads the first number back into the ACC
            fprintf(filePtr, "LOAD _t%d\n", num1);
            // do multiplication
            fprintf(filePtr, "MULT _t%d\n", num2);

            // release the temp vars
            freeTempVar(num1);
            freeTempVar(num2);

            NPrime(node->child3);
        }
    }
}

// no codegen
// <M> <APrime>
// c1  c2
static void A(token* node) {
    if (node) {
        M(node->child1);
        APrime(node->child2);
    }
}

// code gen
// /  <M> <APrime> | empty
// c1 c2  c3       |
static void APrime(token* node) {
    if (node) {
        // store the numerator for later
        int numerator = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", numerator);

        M(node->child2);

        // store the denominator
        int denominator = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", denominator);

        // loads the numerator back into the ACC
        fprintf(filePtr, "LOAD _t%d\n", numerator);
        // do the division
        fprintf(filePtr, "DIV _t%d\n", denominator);

        // release the temp vars
        freeTempVar(numerator);
        freeTempVar(denominator);

        APrime(node->child3);
    }
}

// code gen
//  :<M> | <R>
// c1 c2 | c1
static void M(token* node) {
    if (node) {
        // negation
        if (node->child1->tokId == OP_tk && *node->child1->tokenInstance == ':') {
            // get the value of M into the ACC
            M(node->child2);
            // multiply the value of ACC by -1
            fprintf(filePtr, "MULT -1\n");
        }
        // otherwise R
        else {
            R(node->child1);
        }
    }
}

// code gen
// (  <expr>  ) | Identifier | Integer
// c1 c2      c3| c1         | c1
static void R(token* node) {
    if (node) {
        // ( <expr> )
        if (node->child1->tokId == DELIM_tk || *node->child1->tokenInstance == '(') {
            expr(node->child2);
        }
        // identifier
        else if (node->child1->tokId == IDENT_tk) {
            // identifier being refrenced
            // load the identifier into the ACC
            int pos = find(node->child1->tokenInstance);
            fprintf(filePtr, "STACKR %d\n", pos);
        }
        // number
        else if (node->child1->tokId == NUM_tk) {
            // numerical constant
            int val = atoi(node->child1->tokenInstance);
            fprintf(filePtr, "LOAD %d\n", val);
        }
    }
}

// code gen
// > | < | == | ...
// c1| c1| c1 | c1
static void RO(token* node) {
    if (node) {
        // the difference between two expressions will be in the ACC
        // greater than
        if (!strcmp(node->child1->tokenInstance, ">")) {
            // if ACC is positive
            fprintf(filePtr, "BRPOS _cT%d\n", conditional); // if true
            fprintf(filePtr, "BR _cF%d\n", conditional); // if false
        }
        // less than
        else if (!strcmp(node->child1->tokenInstance, "<")) {
            // if ACC is negative
            fprintf(filePtr, "BRNEG _cT%d\n", conditional); // if true
            fprintf(filePtr, "BR _cF%d\n", conditional); // if false
        }
        // equal to
        else if (!strcmp(node->child1->tokenInstance, "==")) {
            // if ACC is zero
            fprintf(filePtr, "BRZERO _cT%d\n", conditional); // if true
            fprintf(filePtr, "BR _cF%d\n", conditional); // if false
        }
        // not equal to
        else if (!strcmp(node->child1->tokenInstance, "...")) {
            // if ACC is not zero
            fprintf(filePtr, "BRZERO _cF%d\n", conditional); // if true
            fprintf(filePtr, "BR _cT%d\n", conditional); // if false
        }
    }
}

// code gen
// if [  <expr> <RO> <expr> ]  then <stat> <else>
// c1 c2 c3     c4   c5     c6 c7   c8     c9
static void ifTerm(token* node) {
    if (node) {
        // first evaluate the conditional
        // get first expression
        expr(node->child3);
        int num1 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num1); // store it

        // get the second expression
        expr(node->child5);
        int num2 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num2); // store it

        // loads the first number back into the ACC
        fprintf(filePtr, "LOAD _t%d\n", num1);
        // find the difference
        fprintf(filePtr, "SUB _t%d\n", num2);

        // release the temp vars
        freeTempVar(num1);
        freeTempVar(num2);

        // then use the resulting value in comparision
        RO(node->child4);
        
        // store the conditional used by RO for the later options
        int conditionalNum = conditional;
        conditional++; // increment conditional to prevent collisions with conditionals in statement

        // setup labels for RO to jump to
        fprintf(filePtr, "_cT%d: NOOP\n", conditionalNum); // true
        // then
        stat(node->child8);

        // jump to where the end of the else part would be
        fprintf(filePtr, "BR _cE%d\n", conditionalNum); // if false

        fprintf(filePtr, "_cF%d: NOOP\n", conditionalNum); // false

        // else
        elseTerm(node->child9);

        // after else
        fprintf(filePtr, "_cE%d: NOOP\n", conditionalNum); // skip else if true
    }
}

// code gen
// else <stat> | empty
// c1   c2     |
static void elseTerm(token* node) {
    stat(node->child2);
}

// code gen, while RO conditional is true
// while [  <expr> <RO> <expr> ]  <stat>
// c1    c2 c3     c4   c5     c6 c7
static void loop1(token* node) {
    if (node) {
        // store the conditional used by RO for the later options
        int conditionalNum = conditional;

        // print the start label at the top of the loop
        fprintf(filePtr, "_LT%d: NOOP\n", conditionalNum); // loop start

        // then evaluate the conditional
        // get first expression
        expr(node->child3);
        int num1 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num1); // store it

        // get the second expression
        expr(node->child5);
        int num2 = getTempVar();
        fprintf(filePtr, "STORE _t%d\n", num2); // store it

        // loads the first number back into the ACC
        fprintf(filePtr, "LOAD _t%d\n", num1);
        // find the difference
        fprintf(filePtr, "SUB _t%d\n", num2);

        // release the temp vars
        freeTempVar(num1);
        freeTempVar(num2);

        // then use the resulting value in comparision
        RO(node->child4);
        conditional++; // increment conditional to prevent collisions with conditionals in statement

        fprintf(filePtr, "_cT%d: NOOP\n", conditionalNum); // true

        stat(node->child7);

        // return to the top of the loop
        fprintf(filePtr, "BR _LT%d\n", conditionalNum);
        // if RO returned false, exit loop
        fprintf(filePtr, "_cF%d: NOOP\n", conditionalNum); // false   
    }
}

// code gen, until expr is non zero
// until [  <expr> ]  <stat>
// c1    c2 c3     c4 c5 
static void loop2(token* node) {
    if (node) {
        int conditionalNum = conditional;

        // print the start label at the top of the loop
        fprintf(filePtr, "_LT%d: NOOP\n", conditionalNum); // loop start

        // evaluate the expression into ACC
        expr(node->child3);

        // if expression is zero goto statments
        fprintf(filePtr, "BRZERO _LS%d\n", conditionalNum);
        fprintf(filePtr, "BR _LE%d\n", conditionalNum); // if not zero goto exit

        fprintf(filePtr, "_LS%d: NOOP\n", conditionalNum); // statment start   

        stat(node->child5);

        // goto top label
        fprintf(filePtr, "BR _LT%d\n", conditionalNum);

        // exit label
        fprintf(filePtr, "_LE%d: NOOP\n", conditionalNum);  
    }
}

// code gen, assignment
// set Identifier =  <expr>
// c1  c2         c3 c4
static void assign(token* node) {
    if (node) {
        // get the location of the variable on the stack
        int pos = find(node->child2->tokenInstance);
        // evalutate the expression
        expr(node->child4);
        // write the resulting ACC to the stack location
        fprintf(filePtr, "STACKW %d\n", pos);
    }
}

// code gen
// portal Identifer
// c1     c2
static void label(token* node) {
    if (node) {
        // print the label for goto
        fprintf(filePtr, "%s: NOOP\n", node->child2->tokenInstance);
    }
}

// code gen
// gateway Identifier
// c1      c2
static void gotoTerm(token* node) {
    if (node) {
        // print the goto function
        fprintf(filePtr, "BR %s\n", node->child2->tokenInstance);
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

    // allocate room on the statck
    fprintf(filePtr, "PUSH\n");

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

    // deallocate the stack
    fprintf(filePtr, "POP\n");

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

// get an open variable for temporary use, reuse one if its free, create a new one if none are
static int getTempVar() {
    int i = 0;
    while (tempVarsInUse[i] > 0 && i < STACKSIZE) {
        i++;
    }
    tempVarsInUse[i] = 1;
    return i;
}

// frees a temp variable, using the given variable number
static void freeTempVar(int tempVar) {
    // sets it to free
    tempVarsInUse[tempVar] = 0;
}

