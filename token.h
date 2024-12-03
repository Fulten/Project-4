// Name: Robert Reinholdt Date: 9/29/2024

#ifndef HEADER_TOKEN
#define HEADER_TOKEN

typedef struct tokenStruct {
    int tokId;
    char* tokenInstance;
    // represents line# and char# formatted "line.char"
    char* location;
    
    struct tokenStruct* child1; 
    struct tokenStruct* child2;
    struct tokenStruct* child3;
    struct tokenStruct* child4;
    struct tokenStruct* child5;
    struct tokenStruct* child6;
    struct tokenStruct* child7;
    struct tokenStruct* child8;
    struct tokenStruct* child9;
} token;

#endif