#include <stdio.h>
#include "radix.h"


int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Error: Invalid arguments. Usage: %s <input_file> <output_file>\n", argv[0]);
        return 1;
    }

    Status status = process(argv[1], argv[2]);
    if (status == STATUS_OK) return 0;
    if (status == STATUS_ARGUMENT) fprintf(stderr, "Error: Invalid arguments or input and output are the same file.\n");
    else if (status == STATUS_MEMORY) fprintf(stderr, "Error: Not enough memory to process a number.\n");
    else if (status == STATUS_INPUT) fprintf(stderr, "Error: Could not read the input file.\n");
    else if (status == STATUS_OUTPUT) fprintf(stderr, "Error: Could not write the output file.\n");
    else if (status == STATUS_INVALID_DIGIT) fprintf(stderr, "Error: A token contains a character that is not a digit in base 36.\n");
    else fprintf(stderr, "Error: Task 8 failed.\n");
    return 1;
}