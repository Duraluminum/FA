#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include "huffman.h"


static void heap_push(HuffmanNode **heap, size_t *size, HuffmanNode *node) {
    size_t position = (*size)++;

    while (position > 0) {
        size_t parent = (position - 1) / 2;
        if (heap[parent]->frequency <= node->frequency) break;
        heap[position] = heap[parent];
        position = parent;
    }

    heap[position] = node;
}

static HuffmanNode *heap_pop(HuffmanNode **heap, size_t *size) {
    HuffmanNode *result = heap[0];
    HuffmanNode *last = heap[--(*size)];
    size_t position = 0;

    while (position * 2 + 1 < *size) {
        size_t child = position * 2 + 1;

        if (child + 1 < *size && heap[child + 1]->frequency < heap[child]->frequency)
            child++;
        if (last->frequency <= heap[child]->frequency) break;

        heap[position] = heap[child];
        position = child;
    }

    if (*size != 0) heap[position] = last;

    return result;
}

static void make_codes(const HuffmanNode *node, char *path, size_t depth, char codes[256][257]) {
    if (node == NULL) return;

    if (node->left == NULL && node->right == NULL) {
        if (depth == 0) {
            codes[node->value][0] = '0';
            codes[node->value][1] = '\0';
        } else {
            for (size_t i = 0; i < depth; i++) codes[node->value][i] = path[i];
            codes[node->value][depth] = '\0';
        }

        return;
    }

    if (node->left != NULL) {
        path[depth] = '0';
        make_codes(node->left, path, depth + 1, codes);
    }

    if (node->right != NULL) {
        path[depth] = '1';
        make_codes(node->right, path, depth + 1, codes);
    }
}


Status analyze_file(const char *path, HuffmanResult *result) {
    if (path == NULL || path[0] == '\0' || result == NULL) return STATUS_ARGUMENT;

    memset(result, 0, sizeof(HuffmanResult));

    FILE *file = fopen(path, "rb");
    if (file == NULL) return STATUS_OPEN;

    unsigned char buffer[65536];
    uint64_t file_size = 0;
    int read_error = 0;

    for (;;) {
        size_t amount = fread(buffer, 1, sizeof(buffer), file);

        if ((uint64_t)amount > UINT64_MAX - file_size) {
            fclose(file);
            return STATUS_OVERFLOW;
        }

        file_size += (uint64_t)amount;

        for (size_t i = 0; i < amount; i++) {
            uint64_t *frequency = &result->frequencies[buffer[i]];

            if (*frequency == UINT64_MAX) {
                fclose(file);
                return STATUS_OVERFLOW;
            }

            (*frequency)++;
        }

        if (amount < sizeof(buffer)) {
            if (!feof(file)) read_error = 1;
            break;
        }
    }

    if (fclose(file) != 0) read_error = 1;
    if (read_error) return STATUS_INPUT;

    HuffmanNode nodes[511];
    HuffmanNode *heap[511];
    memset(nodes, 0, sizeof(nodes));

    size_t heap_size = 0;
    size_t node_count = 0;

    for (size_t i = 0; i < 256; i++) {
        if (result->frequencies[i] == 0) continue;

        nodes[node_count].value = (unsigned char)i;
        nodes[node_count].frequency = result->frequencies[i];
        heap_push(heap, &heap_size, &nodes[node_count]);
        node_count++;
    }

    while (heap_size > 1) {
        HuffmanNode *left = heap_pop(heap, &heap_size);
        HuffmanNode *right = heap_pop(heap, &heap_size);

        if (UINT64_MAX - left->frequency < right->frequency) return STATUS_OVERFLOW;

        nodes[node_count].frequency = left->frequency + right->frequency;
        nodes[node_count].left = left;
        nodes[node_count].right = right;
        heap_push(heap, &heap_size, &nodes[node_count]);
        node_count++;
    }

    if (heap_size == 1) {
        char path_buffer[256];
        make_codes(heap[0], path_buffer, 0, result->codes);
    }

    uint64_t encoded_bits = 0;

    for (size_t i = 0; i < 256; i++) {
        if (result->frequencies[i] == 0) continue;

        size_t code_length = strlen(result->codes[i]);

        if (code_length != 0 && result->frequencies[i] > (UINT64_MAX - encoded_bits) / code_length)
            return STATUS_OVERFLOW;

        encoded_bits += result->frequencies[i] * (uint64_t)code_length;
    }

    result->original_bytes = file_size;
    result->encoded_bits = encoded_bits;
    result->encoded_bytes = encoded_bits / 8U + (encoded_bits % 8U != 0U);
    result->saving_percent = file_size == 0 ? 0.0 : 100.0 * (1.0 - (double)result->encoded_bytes / (double)file_size);

    return STATUS_OK;
}

void print_huffman_result(const HuffmanResult *result) {
    if (result == NULL) return;

    printf("Byte\tFrequency\tCode\n");

    for (size_t i = 0; i < 256; i++) {
        if (result->frequencies[i] == 0) continue;

        printf("%zu\t%" PRIu64 "\t\t%s\n", i, result->frequencies[i], result->codes[i]);
    }

    printf("Original size: %" PRIu64 " bytes\n", result->original_bytes);
    printf("Encoded size: %" PRIu64 " bits\n", result->encoded_bits);
    printf("Encoded size: %" PRIu64 " bytes\n", result->encoded_bytes);
    printf("Saving: %.2f%%\n", result->saving_percent);
}