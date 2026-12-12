
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "../../include/search.h"


#define BLOCK_SIZE 65536


static size_t my_strlen(const char *str) {
    size_t length = 0;
    while (str[length] != '\0')
        length++;

    return length;
}

static size_t *build_prefix(const char *needle, size_t length) {
    size_t *prefix;
    size_t i, matched;

    if (length > SIZE_MAX / sizeof(size_t)) return NULL;

    prefix = (size_t *)malloc(length * sizeof(size_t));
    if (prefix == NULL) return NULL;

    prefix[0] = 0;
    matched = 0;

    for (i = 1; i < length; i++) {
        while (matched > 0 && needle[i] != needle[matched])
            matched = prefix[matched - 1];

        if (needle[i] == needle[matched])
            matched++;

        prefix[i] = matched;
    }

    return prefix;
}

static SearchStatus search_file(FILE *file, const char *needle, size_t needle_length) {
    unsigned char buffer[BLOCK_SIZE];
    size_t *prefix;
    size_t *lines, *columns;
    size_t line = 1, column = 1;
    size_t matched = 0, position = 0;
    size_t read_count, i;
    SearchStatus status = SEARCH_OK;

    if (needle_length > SIZE_MAX / sizeof(size_t)) return SEARCH_MEMORY;

    prefix = build_prefix(needle, needle_length);
    if (prefix == NULL) return SEARCH_MEMORY;

    lines = (size_t *)malloc(needle_length * sizeof(size_t));
    columns = (size_t *)malloc(needle_length * sizeof(size_t));

    if (lines == NULL || columns == NULL) {
        free(prefix);
        free(lines);
        free(columns);
        return SEARCH_MEMORY;
    }

    while ((read_count = fread(buffer, 1, BLOCK_SIZE, file)) > 0) {
        for (i = 0; i < read_count; i++) {
            unsigned char ch = buffer[i];

            lines[position] = line;
            columns[position] = column;

            while (matched > 0 && ch != (unsigned char)needle[matched])
                matched = prefix[matched - 1];

            if (ch == (unsigned char)needle[matched])
                matched++;

            if (matched == needle_length) {
                size_t start = (position + 1) % needle_length;

                if (printf("Line %zu, character %zu\n", lines[start], columns[start]) < 0) {
                    status = SEARCH_OUTPUT;
                    break;
                }

                matched = prefix[matched - 1];
            }

            if (ch == '\n') {
                line++;
                column = 1;
            } else {
                column++;
            }

            position++;
            if (position == needle_length) position = 0;
        }

        if (status != SEARCH_OK) break;

        if (read_count < BLOCK_SIZE) {
            if (!feof(file)) status = SEARCH_INPUT;
            break;
        }
    }

    free(prefix);
    free(lines);
    free(columns);

    return status;
}

SearchStatus find_in_files_array(const char *substring, size_t count, const char *const *paths) {
    size_t needle_length, file_index;
    SearchStatus result = SEARCH_OK;

    if (substring == NULL || paths == NULL || count == 0) return SEARCH_ARGUMENT;

    needle_length = my_strlen(substring);
    if (needle_length == 0) return SEARCH_EMPTY;

    for (file_index = 0; file_index < count; file_index++) {
        FILE *file;
        SearchStatus status;

        if (paths[file_index] == NULL || paths[file_index][0] == '\0')
            return SEARCH_ARGUMENT;

        file = fopen(paths[file_index], "rb");
        if (file == NULL) {
            fprintf(stderr, "Error opening file: %s\n", paths[file_index]);
            result = SEARCH_OPEN;
            continue;
        }

        if (printf("File: %s\n", paths[file_index]) < 0) {
            status = SEARCH_OUTPUT;
        } else {
            status = search_file(file, substring, needle_length);
        }

        if (fclose(file) != 0 && status == SEARCH_OK)
            status = SEARCH_INPUT;

        if (status != SEARCH_OK) {
            if (status == SEARCH_INPUT)
                fprintf(stderr, "Error reading file: %s\n", paths[file_index]);

            result = status;
        }
    }

    return result;
}
