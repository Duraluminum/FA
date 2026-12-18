#include <stdio.h>
#include "huffman.h"


static Status print_error(Status status) {
    const char *message;

    switch (status) {
        case STATUS_ARGUMENT: message = "Invalid function argument"; break;
        case STATUS_MEMORY: message = "Memory allocation error"; break;
        case STATUS_INPUT: message = "Input error"; break;
        case STATUS_NUMBER: message = "Invalid number"; break;
        case STATUS_OUTPUT: message = "Output error"; break;
        case STATUS_OPEN: message = "Cannot open input file"; break;
        case STATUS_NOT_FOUND: message = "Requested item not found"; break;
        case STATUS_OVERFLOW: message = "File size or frequency overflow"; break;
        default: message = "Unknown error"; break;
    }

    if (fprintf(stderr, "%s\n", message) < 0) return STATUS_OUTPUT;

    return status;
}

int main(int argc, char **argv) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Invalid arguments. Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    HuffmanResult result;
    Status status = analyze_file(argv[1], &result);

    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    print_huffman_result(&result);

    return 0;
}