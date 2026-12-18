#ifndef RADIX_H
#define RADIX_H


typedef enum {
    STATUS_TOKEN_OK = 0,
    STATUS_TOKEN_END,
    STATUS_TOKEN_MEMORY,
    STATUS_TOKEN_INPUT,
    STATUS_TOKEN_INVALID
} TokenStatus;

typedef enum {
    STATUS_OK = 0,
    STATUS_ARGUMENT,
    STATUS_MEMORY,
    STATUS_INPUT,
    STATUS_OUTPUT,
    STATUS_INVALID_DIGIT
} Status;

Status process(const char *input_path, const char *output_path);

#endif