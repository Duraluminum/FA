#include <stdio.h>
#include "fractions.h"


int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <base> <fraction1> [fraction2 ...]\n", argv[0]);
        return 1;
    }

    unsigned int base = 0;
    const char *s = argv[1];

    if (*s == '\0') {
        fprintf(stderr, "Error: base must be an integer in range [2; 36]\n");
        return 1;
    }

    while (*s != '\0') {
        if (*s < '0' || *s > '9') {
            fprintf(stderr, "Error: base must be an integer in range [2; 36]\n");
            return 1;
        }

        unsigned int digit = (unsigned int)(*s - '0');
        if (base > (36 - digit) / 10) {
            fprintf(stderr, "Error: base must be an integer in range [2; 36]\n");
            return 1;
        }

        base = base * 10 + digit;
        s++;
    }

    if (base < 2 || base > 36) {
        fprintf(stderr, "Error: base must be an integer in range [2; 36]\n");
        return 1;
    }

    Status status = process_fractions(base, argc - 2, (const char *const *)&argv[2]);

    return status == STATUS_OK ? 0 : 1;
}