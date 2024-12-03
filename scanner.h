// Name: Robert Reinholdt Date: 9/29/2024

#ifndef SCANNER_TOKEN
#define SCANNER_TOKEN

typedef struct tokenStruct token;

char* getTokenName(int tokId);
int scannerSetData(char* fileData);
void scannerCloseData();
token* scanner();
int testScanner();

#endif