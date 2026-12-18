#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <sys/stat.h>
#include "tokens.h"


static char digit_symbol(int value) {
    if (value < 10) return (char)('0' + value);
    return (char)('A' + value - 10);
}

static int same_file(const char *first, const char *second) {
    if (first == NULL || second == NULL) return 0;
    if (strcmp(first, second) == 0) return 1;

    struct stat first_info;
    struct stat second_info;

    if (stat(first, &first_info) != 0 || stat(second, &second_info) != 0) return 0;

    if (first_info.st_ino == 0 || second_info.st_ino == 0) return 0;

    return first_info.st_dev == second_info.st_dev && first_info.st_ino == second_info.st_ino;
}

static Status read_token(FILE *file, char **token, size_t *token_length, int *has_token) {
    if (file == NULL || token == NULL || token_length == NULL || has_token == NULL) return STATUS_ARGUMENT;
    *token = NULL;
    *token_length = 0;
    *has_token = 0;

    int character;
    do {
        character = fgetc(file);
    } while (character != EOF && isspace((unsigned char)character));

    if (character == EOF) return feof(file) ? STATUS_OK : STATUS_INPUT;

    size_t capacity = 64;
    size_t length = 0;
    char *buffer = (char *)malloc(capacity);
    if (buffer == NULL) return STATUS_MEMORY;

    while (character != EOF && !isspace((unsigned char)character)) {
        if (length + 1 >= capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(buffer);
                return STATUS_MEMORY;
            }
            size_t new_capacity = capacity * 2;
            char *new_buffer = (char *)realloc(buffer, new_capacity);
            if (new_buffer == NULL) {
                free(buffer);
                return STATUS_MEMORY;
            }
            buffer = new_buffer;
            capacity = new_capacity;
        }
        buffer[length++] = (char)(unsigned char)character;
        character = fgetc(file);
    }

    if (character == EOF && !feof(file)) {
        free(buffer);
        return STATUS_INPUT;
    }

    buffer[length] = '\0';
    *token = buffer;
    *token_length = length;
    *has_token = 1;
    return STATUS_OK;
}

static Status write_token(FILE *output, const char *token, size_t token_length, int *has_previous) {
    if (output == NULL || token == NULL || has_previous == NULL) return STATUS_ARGUMENT;
    if (*has_previous && fputc(' ', output) == EOF) return STATUS_OUTPUT;
    if (token_length > 0 && fwrite(token, 1, token_length, output) != token_length) return STATUS_OUTPUT;
    *has_previous = 1;
    return STATUS_OK;
}

Status interleave(const char *first_path, const char *second_path, const char *output_path) {
    if (first_path == NULL || second_path == NULL || output_path == NULL
        || first_path[0] == '\0' || second_path[0] == '\0' || output_path[0] == '\0') return STATUS_ARGUMENT;
    if (same_file(first_path, second_path) || same_file(first_path, output_path)
        || same_file(second_path, output_path)) return STATUS_SAME_FILE;

    FILE *first = fopen(first_path, "rb");
    if (first == NULL) return STATUS_INPUT;

    FILE *second = fopen(second_path, "rb");
    if (second == NULL) {
        fclose(first);
        return STATUS_INPUT;
    }

    FILE *output = fopen(output_path, "wb");
    if (output == NULL) {
        fclose(first);
        fclose(second);
        return STATUS_OUTPUT;
    }

    Status status = STATUS_OK;
    int has_previous = 0;
    int first_done = 0;
    int second_done = 0;

    while (!first_done || !second_done) {
        char *token = NULL;
        size_t token_length = 0;
        int has_token = 0;

        if (!first_done) {
            status = read_token(first, &token, &token_length, &has_token);
            if (status != STATUS_OK) break;
            if (has_token) status = write_token(output, token, token_length, &has_previous);
            else first_done = 1;
            free(token);
            token = NULL;
            if (status != STATUS_OK) break;
        }

        if (!second_done) {
            status = read_token(second, &token, &token_length, &has_token);
            if (status != STATUS_OK) break;
            if (has_token) status = write_token(output, token, token_length, &has_previous);
            else second_done = 1;
            free(token);
            if (status != STATUS_OK) break;
        }
    }

    if (status == STATUS_OK && has_previous && fputc('\n', output) == EOF) status = STATUS_OUTPUT;
    if (fclose(first) != 0 && status == STATUS_OK) status = STATUS_INPUT;
    if (fclose(second) != 0 && status == STATUS_OK) status = STATUS_INPUT;
    if (fclose(output) != 0 && status == STATUS_OK) status = STATUS_OUTPUT;
    return status;
}

static int lowercase_ascii(int character) {
    if (character >= 'A' && character <= 'Z') return character - 'A' + 'a';
    return character;
}

static Status write_code(FILE *output, unsigned int value, unsigned int base) {
    char reversed[16];
    size_t length = 0;
    do {
        reversed[length++] = digit_symbol((int)(value % base));
        value /= base;
    } while (value > 0);

    while (length > 0) {
        if (fputc(reversed[--length], output) == EOF) return STATUS_OUTPUT;
    }

    return STATUS_OK;
}

static Status write_transformed_token(FILE *output, const char *token, size_t token_length, size_t position) {
    if (output == NULL || token == NULL || position == 0) return STATUS_ARGUMENT;

    if (position % 10 == 0) {
        for (size_t i = 0; i < token_length; i++) {
            unsigned int value = (unsigned int)(unsigned char)lowercase_ascii((unsigned char)token[i]);
            Status status = write_code(output, value, 4U);
            if (status != STATUS_OK) return status;
        }
        return STATUS_OK;
    }

    if (position % 2 == 0) {
        for (size_t i = 0; i < token_length; i++) {
            int character = lowercase_ascii((unsigned char)token[i]);
            if (fputc(character, output) == EOF) return STATUS_OUTPUT;
        }
        return STATUS_OK;
    }

    if (position % 5 == 0) {
        for (size_t i = 0; i < token_length; i++) {
            Status status = write_code(output, (unsigned int)(unsigned char)token[i], 8U);
            if (status != STATUS_OK) return status;
        }
        return STATUS_OK;
    }

    return token_length > 0 && fwrite(token, 1, token_length, output) != token_length ? STATUS_OUTPUT : STATUS_OK;
}

Status transform(const char *input_path, const char *output_path) {
    if (input_path == NULL || output_path == NULL || input_path[0] == '\0' || output_path[0] == '\0')
        return STATUS_ARGUMENT;
    if (same_file(input_path, output_path)) return STATUS_SAME_FILE;

    FILE *input = fopen(input_path, "rb");
    if (input == NULL) return STATUS_INPUT;

    FILE *output = fopen(output_path, "wb");
    if (output == NULL) {
        fclose(input);
        return STATUS_OUTPUT;
    }

    Status status = STATUS_OK;
    size_t position = 0;
    int has_previous = 0;

    while (status == STATUS_OK) {
        char *token = NULL;
        size_t token_length = 0;
        int has_token = 0;
        status = read_token(input, &token, &token_length, &has_token);
        if (status != STATUS_OK || !has_token) {
            free(token);
            break;
        }

        if (position == SIZE_MAX) {
            free(token);
            status = STATUS_MEMORY;
            break;
        }

        position++;
        
        if (has_previous && fputc(' ', output) == EOF) status = STATUS_OUTPUT;
        if (status == STATUS_OK) status = write_transformed_token(output, token, token_length, position);
        if (status == STATUS_OK) has_previous = 1;
        free(token);
    }

    if (status == STATUS_OK && has_previous && fputc('\n', output) == EOF) status = STATUS_OUTPUT;
    if (fclose(input) != 0 && status == STATUS_OK) status = STATUS_INPUT;
    if (fclose(output) != 0 && status == STATUS_OK) status = STATUS_OUTPUT;
    return status;
}