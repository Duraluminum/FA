#ifndef RESIDENTS_H
#define RESIDENTS_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#define READ_BUFFER_SIZE 65536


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

typedef struct {
    FILE *file;
    unsigned char buffer[READ_BUFFER_SIZE];
    size_t position;
    size_t length;
} Reader;

typedef struct Liver Liver;

typedef struct {
    Liver **states;
    size_t count;
    size_t capacity;
} UndoStack;

struct Liver {
    char *surname;
    char *name;
    char *patronymic;
    int day;
    int month;
    int year;
    char sex;
    double income;
    struct Liver *next;
};

void reader_init(Reader *reader, FILE *file);
int reader_line(Reader *reader, char **line, size_t *length);
int parse_unsigned(const char *text, uint64_t *value);
int parse_real(const char *text, double *value);
Status liver_load(Reader *reader, Liver **head);
Status liver_save(const Liver *head, const char *path);
void liver_free(Liver *head);
Status liver_clone(const Liver *source, Liver **copy);
Status liver_insert(Liver **head, const Liver *person);
Status liver_remove(Liver **head, const char *surname, const char *name, int day, int month, int year);
Status liver_replace(Liver **head, const char *surname, const char *name, int day, int month, int year, const Liver *replacement);
void liver_print(const Liver *head);
int liver_valid_date(int day, int month, int year);
int liver_parse_date(const char *text, int *day, int *month, int *year);


#endif