#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <sys/stat.h>
#include "radix.h"


static int digit_value(int value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'z') return value - 'a' + 10;
    if (value >= 'A' && value <= 'Z') return value - 'A' + 10;
    return -1;
}

static int same_file(const char *first, const char *second) {
    if (first == NULL || second == NULL) return 0;
    if (strcmp(first, second) == 0) return 1;

    struct stat first_info;
    struct stat second_info;
    if (stat(first, &first_info) != 0 || stat(second, &second_info) != 0) return 0;

    return first_info.st_dev == second_info.st_dev && first_info.st_ino == second_info.st_ino;
}

static TokenStatus read_stream_token(FILE *file, char **token) {
    if (file == NULL || token == NULL) return STATUS_TOKEN_INPUT;
    *token = NULL;

    int character;
    do {
        character = fgetc(file);
    } while (character != EOF && isspace((unsigned char)character));

    if (character == EOF) return feof(file) ? STATUS_TOKEN_END : STATUS_TOKEN_INPUT;

    size_t capacity = 64;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (buffer == NULL) return STATUS_TOKEN_MEMORY;

    while (character != EOF && !isspace((unsigned char)character)) {
        if (character == 0) {
            free(buffer);
            while ((character = fgetc(file)) != EOF && !isspace((unsigned char)character)) { }
            return STATUS_TOKEN_INVALID;
        }
        if (length + 1 >= capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(buffer);
                return STATUS_TOKEN_MEMORY;
            }

            size_t new_capacity = capacity * 2;
            char *new_buffer = (char *)realloc(buffer, new_capacity);
            if (new_buffer == NULL) {
                free(buffer);
                return STATUS_TOKEN_MEMORY;
            }

            buffer = new_buffer;
            capacity = new_capacity;
        }

        buffer[length++] = (char)(unsigned char)character;
        character = fgetc(file);
    }

    if (character == EOF && !feof(file)) {
        free(buffer);
        return STATUS_TOKEN_INPUT;
    }

    buffer[length] = '\0';
    *token = buffer;
    return STATUS_TOKEN_OK;
}

static Status find_minimum_base(const char *number, int *base, size_t *first_nonzero) {
    if (number == NULL || base == NULL || first_nonzero == NULL || number[0] == '\0') return STATUS_ARGUMENT;

    int maximum_digit = 0;
    size_t length = strlen(number);
    for (size_t i = 0; i < length; i++) {
        int digit = digit_value((unsigned char)number[i]);
        if (digit < 0 || digit >= 36) return STATUS_INVALID_DIGIT;
        if (digit > maximum_digit) maximum_digit = digit;
    }

    *base = maximum_digit + 1;
    if (*base < 2) *base = 2;

    *first_nonzero = 0;
    while (*first_nonzero + 1 < length && number[*first_nonzero] == '0') (*first_nonzero)++;
    return STATUS_OK;
}

static Status convert_to_decimal(const char *number, size_t start, int base, char **result) {
    if (number == NULL || result == NULL || start >= strlen(number) || base < 2 || base > 36) return STATUS_ARGUMENT;
    *result = NULL;

    size_t length = strlen(number) - start;
    if (length > (SIZE_MAX - 2) / 2) return STATUS_MEMORY;
    size_t capacity = length * 2 + 2;
    unsigned char *digits = (unsigned char *)calloc(capacity, sizeof(unsigned char));
    if (digits == NULL) return STATUS_MEMORY;

    size_t used = 1;
    for (size_t i = start; number[i] != '\0'; i++) {
        int digit = digit_value((unsigned char)number[i]);
        if (digit < 0 || digit >= base) {
            free(digits);
            return STATUS_INVALID_DIGIT;
        }

        unsigned int carry = (unsigned int)digit;
        for (size_t j = 0; j < used; j++) {
            unsigned int current = (unsigned int)digits[j] * (unsigned int)base + carry;
            digits[j] = (unsigned char)(current % 10U);
            carry = current / 10U;
        }

        while (carry > 0) {
            if (used >= capacity) {
                free(digits);
                return STATUS_MEMORY;
            }
            digits[used++] = (unsigned char)(carry % 10U);
            carry /= 10U;
        }
    }

    char *text = (char *)malloc(used + 1);
    if (text == NULL) {
        free(digits);
        return STATUS_MEMORY;
    }

    for (size_t i = 0; i < used; i++) text[i] = (char)('0' + digits[used - i - 1]);
    text[used] = '\0';
    free(digits);
    *result = text;

    return STATUS_OK;
}

static char *normalized_number(const char *number, size_t start) {
    size_t length = strlen(number + start);
    char *copy = (char *)malloc(length + 1);
    if (copy == NULL) return NULL;

    for (size_t i = 0; i < length; i++) {
        int character = (unsigned char)number[start + i];
        if (character >= 'a' && character <= 'z') character -= 'a' - 'A';
        copy[i] = (char)character;
    }
    copy[length] = '\0';
    return copy;
}

static Status process_number(const char *number, FILE *output) {
    int base;
    size_t first_nonzero;
    Status status = find_minimum_base(number, &base, &first_nonzero);
    if (status != STATUS_OK) return status;

    char *normalized = normalized_number(number, first_nonzero);
    if (normalized == NULL) return STATUS_MEMORY;

    char *decimal = NULL;
    status = convert_to_decimal(number, first_nonzero, base, &decimal);
    if (status != STATUS_OK) {
        free(normalized);
        return status;
    }

    if (fprintf(output, "%s %d %s\n", normalized, base, decimal) < 0) status = STATUS_OUTPUT;
    free(normalized);
    free(decimal);
    return status;
}

Status process(const char *input_path, const char *output_path) {
    if (input_path == NULL || output_path == NULL || input_path[0] == '\0' || output_path[0] == '\0')
        return STATUS_ARGUMENT;
    if (same_file(input_path, output_path)) return STATUS_ARGUMENT;

    FILE *input = fopen(input_path, "rb");
    if (input == NULL) return STATUS_INPUT;
    
    FILE *output = fopen(output_path, "wb");
    if (output == NULL) {
        fclose(input);
        return STATUS_OUTPUT;
    }

    Status status = STATUS_OK;
    while (status == STATUS_OK) {
        char *number = NULL;
        TokenStatus read_status = read_stream_token(input, &number);
        if (read_status == STATUS_TOKEN_END) break;
        if (read_status == STATUS_TOKEN_MEMORY) status = STATUS_MEMORY;
        else if (read_status == STATUS_TOKEN_INPUT) status = STATUS_INPUT;
        else if (read_status == STATUS_TOKEN_INVALID) status = STATUS_INVALID_DIGIT;
        else status = process_number(number, output);
        free(number);
    }

    if (fclose(input) != 0 && status == STATUS_OK) status = STATUS_INPUT;
    if (fclose(output) != 0 && status == STATUS_OK) status = STATUS_OUTPUT;
    return status;
}