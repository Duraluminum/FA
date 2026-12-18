#ifndef TOKENS_H
#define TOKENS_H


typedef enum {
    STATUS_OK = 0,
    STATUS_ARGUMENT,
    STATUS_MEMORY,
    STATUS_INPUT,
    STATUS_OUTPUT,
    STATUS_SAME_FILE
} Status;

Status interleave(const char *first_path, const char *second_path, const char *output_path);
Status transform(const char *input_path, const char *output_path);

#endif