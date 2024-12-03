// Name: Robert Reinholdt Date: 10/29/2024

#ifndef PARSER_TOKEN
#define PARSER_TOKEN

typedef struct tokenStruct token;

token* parser(char* fileName);
void printParseTree(token* parseTreeRoot);
void deleteParseTree(token* parseTreeNode);

#endif