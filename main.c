// name: Robert Reinholdt Date: 9/29/2024

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "staticSemantics.h"
#include "compiler.h"

int main(int argc, char** argv) {

    FILE* filePtr;
	char* fileName;

    // process arguments
	// if we have more than 1 argument the user has either passed us a file name or is doing something wrong
	if (argc > 1) {
		fileName = argv[1];
	} 
    else { // if we did not have a file input read the input stream instead
		fileName = "temp_rw";
		const char* bufferFileName= "temp_rw";
		const int blockSize = 32;
		char buffer[32] = {0};

		filePtr = fopen(bufferFileName, "w");

		if (!filePtr) {
			printf("ERROR: Unable to open buffer file: \"%s\".\n", bufferFileName);
			return EXIT_FAILURE;
		}

		// read the input stream until eof
		for(;;) {
			// inputstream is read into buffer 32 characters at a time
			size_t bytes = fread(buffer, sizeof(char), blockSize, stdin);
			// then buffer is written to a temporary file before being proccessed
			fwrite(buffer, sizeof(char), blockSize, filePtr);

			memset(buffer, 0, sizeof(buffer));

			if (bytes < blockSize) {
				if (feof(stdin)) {
					break;
				}
			}
		}

		fclose(filePtr);
	}

	token* root = NULL;

    // run the parser
    if ((root = parser(fileName)) != NULL) {
        //printf("Scanner Test: Returned Success!\n");
		remove("temp_rw");

		// DEBUG
		//printParseTree(root);

		// run the static semantics check
		staticSemantics(root);

		// run code generation
		compiler(root, fileName);
		printf("Compilation Successful!!\n");

        return EXIT_SUCCESS;
    }
	
    printf("Scanner Test: Returned Failure\n");
	remove("temp_rw");
    return EXIT_FAILURE;
}