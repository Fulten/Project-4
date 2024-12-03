

#include "toFSALookupValue.h"

// converts ascii char value to an integer representing a column in the FSA table
int toFSALookupValue(char inValue) {
    switch (inValue)
    {
    // lowercase
    case '0' ... '9':
        return 0;
    // uppercase
    case 'A' ... 'Z':
        return 1;
    // numeric
    case 'a' ... 'z':
        return 2;
    // non operators
    case '_':
        return 3;
    case '$':
        return 4;
    // operators
    case '=':
        return 5;
    case '<':
        return 6;
    case '>':
        return 7;
    case '.':
        return 8;
    case ':':
        return 9;
    case '+':
        return 10;
    case '-':
        return 11;
    case '*':
        return 12;
    case '/':
        return 13;
    case '^':
        return 14;
    // delenitors
    case '(':
        return 15;
    case ')':
        return 16;
    case ',':
        return 17;
    case '{':
        return 18;
    case '}':
        return 19;
    case ';':
        return 20;
    case '[':
        return 21;
    case ']':
        return 22;
    case '|':
        return 23;
    case '&':
        return 24;
    // whitespace
    case ' ':
    case '\n':
    case '\t':
    case '\r':
    case 0:
        return 25;
    // hash for comments
    case '#':
        return 26;
    // other
    default:
        return -1;
    }
}