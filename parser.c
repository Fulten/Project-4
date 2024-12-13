// Name: Robert Reinholdt Date: 10/29/2024
// in retrospect, i could've greatly simplified my parse trees by cutting non essential non terminals

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scanner.h"
#include "token.h"

// token ID enumeration
enum tokenID 
{IDENT_tk, NUM_tk, KW_tk, BG_tk, END_tk, WHILE_tk, UNTIL_tk, DONE_tk, GATE_tk, EXIT_tk, CIN_tk, COUT_tk,
 TAPE_tk, PORT_tk, IF_tk, THEN_tk, ELSE_tk, SET_tk, FUNC_tk, OP_tk, EOF_tk, ERR_tk, DELIM_tk, KWIDENT_tk};

// struct defs
typedef struct tokenStruct token;

static token* tk;

// private function defs

void printParseTreeInternal(token* parseTreeRoot, int depth);

// functions related to grammer
token* program();
token* block();
token* vars();
token* stats();
token* mStat();
token* stat();

token* expr();
token* exprPrime();
token* N();
token* NPrime();
token* A();
token* APrime();
token* M();
token* R();

token* RO();
token* in();
token* out();
token* ifTerm();
token* elseTerm();
token* loop1();
token* loop2();
token* assign();
token* label();
token* gotoTerm();

token* createNonterminalToken(char* nonTerminalName) {
    token* tok = malloc(sizeof(token));
    tok->tokId = -1; // a negative tk id means its either uninitilized, or is a nonterminal
    tok->tokenInstance = nonTerminalName;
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

// begin <vars> <block> end
token* program() {

    token* tNode = createNonterminalToken("<program>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // check if starting tk is BEGIN
    if (tk->tokId != BG_tk) {
        printf("PARSER ERROR: language syntax always starts with a BEGIN token, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        exit(1);
    }
    
    tNode->child1 = tk;
    tk = scanner();

    tNode->child2 = vars();
    tNode->child3 = block();

    // get the end tk after the block
    if (tk->tokId != END_tk) {
        printf("PARSER ERROR: language syntax always ends with an END token, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        exit(1);
    }
    
    tNode->child4 = tk;
    // this should be an EOF tk
    tk = scanner();
    
    return tNode;
}

token* block() { // { <vars> <stats> }

    token* tNode = createNonterminalToken("<block>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    if (tk->tokId != DELIM_tk || *tk->tokenInstance != '{') {
        printf("PARSER ERROR: block nonterminal should start with an open bracket \"{\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    tNode->child2 = vars();
    tNode->child3 = stats();
    

    if (tk->tokId != DELIM_tk || *tk->tokenInstance != '}') {
        printf("PARSER ERROR: block nonterminal should end with an closed bracket \"}\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }
    
    tNode->child4 = tk;
    tk = scanner();

    return tNode;
}

token* vars() { // empty | identifier Identifier := Integer ; <vars>

    token* tNode = createNonterminalToken("<vars>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // if not keyword identifier token or "identifier", return empty
    if (tk->tokId != KWIDENT_tk) { 
        // TODO
        return NULL;
    }

    tNode->child1 = tk;
    // then it is keyword identifier token
    tk = scanner();

    // check for an identifier
    if (tk->tokId != IDENT_tk) {
        printf("PARSER ERROR: vars, expected Identifier, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    // check for the := operator
    if (tk->tokId != OP_tk || strcmp(tk->tokenInstance, ":=") != 0) {
        printf("PARSER ERROR: expected operator \":=\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child3 = tk;
    tk = scanner();

    // check for a number
    if (tk->tokId != NUM_tk) {
        printf("PARSER ERROR: expected number, recived \"%s\" token instead. location(line.char): %s", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child4 = tk;
    tk = scanner();

    // check for the a semicolon ";"
    if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
        printf("PARSER ERROR: block nonterminal should start with an open bracket \"{\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child5 = tk;
    tk = scanner();

    tNode->child6 = vars();

    return tNode;
}

token* expr() { // <N> <exprPrime>

    token* tNode = createNonterminalToken("<expr>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    tNode->child1 = N();
    tNode->child2 = exprPrime();

    return tNode;
}

token* exprPrime() { // - <expr> | empty

    token* tNode = createNonterminalToken("<exprPrime>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // if operator -, then - <expr>
    if (tk->tokId == OP_tk && *tk->tokenInstance == '-') {

        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = expr();

        return tNode;
    }

    // else empty
    return NULL;
}

token* N() { // <A> <NPrime>

    token* tNode = createNonterminalToken("<N>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    tNode->child1 = A();
    tNode->child2 = NPrime();

    return tNode;
}

token* NPrime() { // + <A> <NPrime> | * <A> <NPrime> | empty

    token* tNode = createNonterminalToken("<NPrime>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // if operator +, then + <NPrime>
    if (tk->tokId == OP_tk && *tk->tokenInstance == '+') {

        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = A();
        tNode->child3 = NPrime();

        return tNode;
    }
    // if operator *, then * <NPrime>
    if (tk->tokId == OP_tk && *tk->tokenInstance == '*') {

        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = A();
        tNode->child3 = NPrime();

        return tNode;
    }

    // else empty
    return NULL;
}

token* A() { // <M> <APrime>

    token* tNode = createNonterminalToken("<A>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    
    tNode->child1 = M();
    tNode->child2 = APrime();

    return tNode;
}

token* APrime() { // / <M> <APrime> | empty

    token* tNode = createNonterminalToken("<APrime>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // if operator / then / <expr>
    if (tk->tokId == OP_tk && *tk->tokenInstance == '/') {
        
        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = M();
        tNode->child3 = APrime();

        return tNode;
    }

    // else empty
    return NULL;
}

token* M() { // :<M> | <R>

    token* tNode = createNonterminalToken("<M>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // if operator : operator then : <M>
    if (tk->tokId == OP_tk && *tk->tokenInstance == ':') {

        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = M();
        tNode->child3 = APrime();

        return tNode;
    }
    else {

        tNode->child1 = R();

        return tNode;
    }
}

token* R() { // ( <expr> ) | Identifier | Integer

    token* tNode = createNonterminalToken("<R>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // if delim (, then ( <expr> )
    if (tk->tokId == DELIM_tk && *tk->tokenInstance == '(') {

        tNode->child1 = tk;
        tk = scanner();

        tNode->child2 = expr();

        if (tk->tokId != DELIM_tk || *tk->tokenInstance != ')') {
            printf("PARSER ERROR: expected \"(\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child3 = tk;
        tk = scanner();

        return tNode;
    }
    // if identifier
    if (tk->tokId == IDENT_tk) {

        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }
    // if number
    if (tk->tokId == NUM_tk) {
    
        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }

    printf("PARSER ERROR: invalid token for stat, recived \"%s\" token. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
    printf("Token Instance: \"%s\"\n", tk->tokenInstance);
    exit(1);
}

token* RO() { // > | < | == | ...

    token* tNode = createNonterminalToken("<RO>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // greater than
    if (tk->tokId == OP_tk && *tk->tokenInstance == '>') {
        
        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }

    // less than
    if (tk->tokId == OP_tk && *tk->tokenInstance == '<') {
        
        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }

    // is equal to
    if (tk->tokId == OP_tk && strcmp(tk->tokenInstance, "==") == 0) {
        
        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }

    // triple dot ...
    if (tk->tokId == OP_tk && strcmp(tk->tokenInstance, "...") == 0) {
        
        tNode->child1 = tk;
        tk = scanner();

        return tNode;
    }

    printf("PARSER ERROR: RO expects a comparison operator, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
    printf("Token Instance: \"%s\"\n", tk->tokenInstance);
    exit(1);
}

token* stats() { // <stat> <mStat>

    token* tNode = createNonterminalToken("<stats>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    tNode->child1 = stat();
    tNode->child2 = mStat();

    return tNode;
}

token* mStat() { // empty | <stat> <mStat>

    token* tNode = createNonterminalToken("<mStat>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // if we're not one of the possible first(stat)
    if (tk->tokId != CIN_tk && tk->tokId != COUT_tk && (tk->tokId != DELIM_tk || *tk->tokenInstance != '{') 
    && tk->tokId != IF_tk && tk->tokId != WHILE_tk && tk->tokId != UNTIL_tk && tk->tokId != SET_tk && tk->tokId != GATE_tk && tk->tokId != PORT_tk) {
        // then return empty
        return NULL;
    }

    // otherwise procced
    tNode->child1 = stat();
    tNode->child2 = mStat();

    return tNode;
}

token* stat() { // <in> ; | <out> ; | <block> | <if> ; | <loop1> ; | <loop2> ; | <assign> ; | <goto> ; | <label> ;

    token* tNode = createNonterminalToken("<stat>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // <in> ;
    if (tk->tokId == CIN_tk) {

        tNode->child1 = in();

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <out> ;
    if (tk->tokId == COUT_tk) {

        tNode->child1 = out();

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <block>
    if (tk->tokId == DELIM_tk || *tk->tokenInstance == '{') {

        tNode->child1 = block();

        return tNode;
    }
    // <if> ;
    if (tk->tokId == IF_tk) {

        tNode->child1 = ifTerm();    

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <loop1> ;
    if (tk->tokId == WHILE_tk) {
        
        tNode->child1 = loop1();      

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <loop2> ;
    if (tk->tokId == UNTIL_tk) {

        tNode->child1 = loop2();   

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <assign> ;
    if (tk->tokId == SET_tk) {

        tNode->child1 = assign();   

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <goto> ;
    if (tk->tokId == GATE_tk) {

        tNode->child1 = gotoTerm();  

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    // <label> ;
    if (tk->tokId == PORT_tk) {

        tNode->child1 = label();    

        // check for a semicolon
        if (tk->tokId != OP_tk || *tk->tokenInstance != ';') {
            printf("PARSER ERROR: expected semicolon \";\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
            printf("Token Instance: \"%s\"\n", tk->tokenInstance);
            exit(1);
        }

        tNode->child2 = tk;
        tk = scanner();

        return tNode;
    }
    
    printf("PARSER ERROR: invalid token for stat, recived \"%s\" token. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
    printf("Token Instance: \"%s\"\n", tk->tokenInstance);
    exit(1);
}

token* in() { // cin Identifier

    token* tNode = createNonterminalToken("<in>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // check for gateway
    if (tk->tokId != CIN_tk) {
        printf("PARSER ERROR: expected cin, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    // check for an identifier
    if (tk->tokId != IDENT_tk) {
        printf("PARSER ERROR: in: expected Identifier, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    return tNode;
}

token* out() { // out <expr>

    token* tNode = createNonterminalToken("<out>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // check for cout
    if (tk->tokId != COUT_tk) {
        printf("PARSER ERROR: expected gateway, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    tNode->child2 = expr();

    return tNode;
}

token* ifTerm() { // if [ <expr> <RO> <expr> ] then <stat> <else>

    token* tNode = createNonterminalToken("<ifTerm>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    
    // check for if
    if (tk->tokId != IF_tk) {
        printf("PARSER ERROR: expected if, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    // check for opening bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != '[') {
        printf("PARSER ERROR: if statement should be deliniated with an opening bracket \"[\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    tNode->child3 = expr();
    tNode->child4 = RO();
    tNode->child5 = expr();

    // check for closing bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != ']') {
        printf("PARSER ERROR: if statment should be terminate with a closed bracket \"]\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child6 = tk;
    tk = scanner();
    
    // check for then
    if (tk->tokId != THEN_tk) {
        printf("PARSER ERROR: expected then, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child7 = tk;
    tk = scanner();

    tNode->child8 = stat();
    tNode->child9 = elseTerm();

    return tNode;
}

token* elseTerm() { // else <stat> | empty

    token* tNode = createNonterminalToken("<elseTerm>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // if not else, then empty
    if (tk->tokId != ELSE_tk) {
        return NULL;
    }

    // else else
    tNode->child1 = tk;
    tk = scanner();

    tNode->child2 = stat();

    return tNode;
}

token* loop1() { // while [ <expr> <RO> <expr> ] <stat>

    token* tNode = createNonterminalToken("<loop1>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // check for while
    if (tk->tokId != WHILE_tk) {
        printf("PARSER ERROR: expected while, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }
    
    tNode->child1 = tk;
    tk = scanner();

    // check for opening bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != '[') {
        printf("PARSER ERROR: if statement should be deliniated with an opening bracket \"[\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    tNode->child3 = expr();
    tNode->child4 = RO();
    tNode->child5 = expr();

    // check for closing bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != ']') {
        printf("PARSER ERROR: if statment should be terminate with a closed bracket \"]\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child6 = tk;
    tk = scanner();

    tNode->child7 = stat();

    return tNode;
}

token* loop2() { // until [ <expr> ] <stat>

    token* tNode = createNonterminalToken("<loop2>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // check for while
    if (tk->tokId != UNTIL_tk) {
        printf("PARSER ERROR: expected until, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    // check for opening bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != '[') {
        printf("PARSER ERROR: if statement should be deliniated with an opening bracket \"[\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    tNode->child3 = expr();

    // check for closing bracket
    if (tk->tokId != DELIM_tk || *tk->tokenInstance != ']') {
        printf("PARSER ERROR: if statment should be terminate with a closed bracket \"]\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child4 = tk;
    tk = scanner();

    tNode->child5 = stat();

    return tNode;
}

token* assign() { // set Identifier = <expr>

    token* tNode = createNonterminalToken("<assign>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // check for set
    if (tk->tokId != SET_tk) {
        printf("PARSER ERROR: expected set, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();
    
    // check for an identifier
    if (tk->tokId != IDENT_tk) {
        printf("PARSER ERROR: assign: expected Identifier, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    // check for assignment operator
    if (tk->tokId != OP_tk || *tk->tokenInstance != '=') {
        printf("PARSER ERROR: expected \"=\", recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }
    
    tNode->child3 = tk;
    tk = scanner();

    tNode->child4 = expr();

    return tNode;
}

token* label() { // portal Identifer

    token* tNode = createNonterminalToken("<label>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }
    // check for gateway
    if (tk->tokId != PORT_tk) {
        printf("PARSER ERROR: expected portal, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();
    
    // check for an identifier
    if (tk->tokId != IDENT_tk) {
        printf("PARSER ERROR: portal: expected Identifier, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    return tNode;
}

token* gotoTerm() { // gateway Identifier

    token* tNode = createNonterminalToken("<gotoTerm>");

    // if we're in an error state, or prematurely hit eof return
    if (tk->tokId == ERR_tk || tk->tokId == EOF_tk) {
        return NULL;
    }

    // check for gateway
    if (tk->tokId != GATE_tk) {
        printf("PARSER ERROR: expected gateway, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child1 = tk;
    tk = scanner();

    // check for an identifier
    if (tk->tokId != IDENT_tk) {
        printf("PARSER ERROR: gateway: expected Identifier, recived \"%s\" token instead. location(line.char): %s\n", getTokenName(tk->tokId), tk->location);
        printf("Token Instance: \"%s\"\n", tk->tokenInstance);
        exit(1);
    }

    tNode->child2 = tk;
    tk = scanner();

    return tNode;
}

// main parser function, return type is used for error states
token* parser(char* fileName) { 

    // tell the scanner what file data to use
    if (scannerSetData(fileName) == EXIT_FAILURE) {
        printf("Error: Scanner unable to access file data!\n");
        return NULL;
    }

    tk = scanner();

    // use parseTreeOut to export the root node of the parse tree
    token* root = program();
    
    scannerCloseData();

    // if we're in an error state
    if (tk->tokId != EOF_tk) {
        return NULL;
    }

    // if everything went well return EXIT_SUCCESS
    return root;
}

// printParseTree recursivly prints a parse tree
void printParseTree(token* parseTreeRoot) {
    if (parseTreeRoot->tokenInstance) {
        printParseTreeInternal(parseTreeRoot, 0);
    }
}

void printParseTreeInternal(token* parseTreeRoot, int depth) {
    if (parseTreeRoot) {

        // we print pairs of spaces in front of the string, 
        // followed by the first character, a colon, then the word
        printf("%*s%s \n", depth, "" , parseTreeRoot->tokenInstance);

        if (parseTreeRoot->child1) {
            printParseTreeInternal(parseTreeRoot->child1, depth + 1);
        }
        if (parseTreeRoot->child2) {
            printParseTreeInternal(parseTreeRoot->child2, depth + 1);
        }
        if (parseTreeRoot->child3) {
            printParseTreeInternal(parseTreeRoot->child3, depth + 1);
        }
        if (parseTreeRoot->child4) {
            printParseTreeInternal(parseTreeRoot->child4, depth + 1);
        }
        if (parseTreeRoot->child5) {
            printParseTreeInternal(parseTreeRoot->child5, depth + 1);
        }
        if (parseTreeRoot->child6) {
            printParseTreeInternal(parseTreeRoot->child6, depth + 1);
        }
        if (parseTreeRoot->child7) {
            printParseTreeInternal(parseTreeRoot->child7, depth + 1);
        }
        if (parseTreeRoot->child8) {
            printParseTreeInternal(parseTreeRoot->child8, depth + 1);
        }
        if (parseTreeRoot->child9) {
            printParseTreeInternal(parseTreeRoot->child9, depth + 1);
        }
    }
}

// deleteParseTree recursivly deallocates and deletes a parse tree
void deleteParseTree(token* parseTreeNode) {
    // TODO
}