#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>


typedef enum {
    STATUS_OK = 0,
    STATUS_ARGUMENT,
    STATUS_MEMORY,
    STATUS_INPUT,
    STATUS_OUTPUT,
    STATUS_NUMBER,
    STATUS_OPEN,
    STATUS_NOT_FOUND,
    STATUS_OVERFLOW
} Status;

typedef struct HuffmanNode {
    uint64_t frequency;
    unsigned char value;
    struct HuffmanNode *left;
    struct HuffmanNode *right;
} HuffmanNode;

typedef struct {
    uint64_t frequencies[256];
    char codes[256][257];
    uint64_t original_bytes;
    uint64_t encoded_bits;
    uint64_t encoded_bytes;
    double saving_percent;
} HuffmanResult;

Status analyze_file(const char *path, HuffmanResult *result);
void print_huffman_result(const HuffmanResult *result);


#endif