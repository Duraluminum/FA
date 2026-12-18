#include <stdio.h>
#include <string.h>
#include "tokens.h"


static Status print_error(Status status) {
    const char *message;

    switch (status) {
        case STATUS_ARGUMENT:
            message = "Invalid arguments. Usage: ./build/task7.out -r <file1> <file2> <output> or ./build/task7.out -a <input> <output>";
            break;
        case STATUS_MEMORY:
            message = "Memory allocation error";
            break;
        case STATUS_INPUT:
            message = "Input file error";
            break;
        case STATUS_OUTPUT:
            message = "Output file error";
            break;
        case STATUS_SAME_FILE:
            message = "File paths must refer to different files";
            break;
        default:
            message = "Unknown error";
            break;
    }

    if (fprintf(stderr, "Error: %s\n", message) < 0) return STATUS_OUTPUT;
    return status;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argv[1] == NULL || strlen(argv[1]) != 2
        || (argv[1][0] != '-' && argv[1][0] != '/')) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    Status status;
    if (argv[1][1] == 'r') {
        if (argc != 5 || argv[2] == NULL || argv[3] == NULL || argv[4] == NULL) {
            print_error(STATUS_ARGUMENT);
            return 1;
        }
        status = interleave(argv[2], argv[3], argv[4]);
    } else if (argv[1][1] == 'a') {
        if (argc != 4 || argv[2] == NULL || argv[3] == NULL) {
            print_error(STATUS_ARGUMENT);
            return 1;
        }
        status = transform(argv[2], argv[3]);
    } else {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }
    return 0;
}