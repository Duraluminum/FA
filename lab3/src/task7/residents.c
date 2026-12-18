#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>
#include "residents.h"


static int append_symbol(char **text, size_t *length, size_t *capacity, unsigned char symbol) {
    if (*length == SIZE_MAX - 1) return 0;

    if (*length + 1 >= *capacity) {
        size_t next = *capacity == 0 ? 128 : *capacity * 2;
        if (next < *capacity) return 0;
        char *new_text = (char *)realloc(*text, next);
        if (new_text == NULL) return 0;
        *text = new_text;
        *capacity = next;
    }

    (*text)[(*length)++] = (char)symbol;
    return 1;
}

void reader_init(Reader *reader, FILE *file) {
    if (reader == NULL) return;
    reader->file = file;
    reader->position = 0;
    reader->length = 0;
}

static int reader_get(Reader *reader, unsigned char *symbol) {
    if (reader == NULL || reader->file == NULL || symbol == NULL) return -2;

    if (reader->file == stdin) {
        size_t count = fread(symbol, 1, 1, reader->file);

        if (count == 0) return feof(reader->file) ? 0 : -2;

        return 1;
    }

    if (reader->position == reader->length) {
        reader->length = fread(reader->buffer, 1, sizeof(reader->buffer), reader->file);
        reader->position = 0;

        if (reader->length == 0) return feof(reader->file) ? 0 : -2;
    }

    *symbol = reader->buffer[reader->position++];

    return 1;
}

int reader_line(Reader *reader, char **line, size_t *length) {
    if (reader == NULL || reader->file == NULL || line == NULL) return -2;

    *line = NULL;
    if (length != NULL) *length = 0;
    char *result = NULL;
    size_t used = 0, capacity = 0;
    unsigned char symbol;
    int status;
    while ((status = reader_get(reader, &symbol)) == 1 && symbol != '\n') {
        if (symbol == 0) {
            free(result);
            return -2;
        }
        if (!append_symbol(&result, &used, &capacity, symbol)) {
            free(result);
            return -1;
        }
    }

    if (status < 0) {
        free(result);
        return -2;
    }
    if (status == 0 && used == 0) {
        free(result);
        return 0;
    }
    if (used > 0 && result[used - 1] == '\r') used--;
    if (result == NULL) {
        result = (char *)malloc(1);
        if (result == NULL) return -1;
    }

    result[used] = '\0';
    *line = result;
    if (length != NULL) *length = used;
    return 1;
}

int parse_unsigned(const char *text, uint64_t *value) {
    if (text == NULL || value == NULL || text[0] == '\0') return 0;

    uint64_t number = 0;
    for (size_t i = 0; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9') return 0;
        uint64_t digit = (uint64_t)(text[i] - '0');
        if (number > (UINT64_MAX - digit) / 10U) return 0;
        number = number * 10U + digit;
    }

    *value = number;
    return 1;
}

int parse_real(const char *text, double *value) {
    if (text == NULL || value == NULL || text[0] == '\0') return 0;

    char *end = NULL;
    double number = strtod(text, &end);
    if (end == text || *end != '\0' || !isfinite(number)) return 0;
    *value = number;
    return 1;
}

static char *copy_text(const char *text) {
    if (text == NULL) return NULL;

    size_t length = strlen(text);
    if (length == SIZE_MAX) return NULL;
    char *copy = (char *)malloc(length + 1);
    if (copy != NULL) memcpy(copy, text, length + 1);
    return copy;
}

static int latin_word(const char *text, int empty_allowed) {
    if (text == NULL || (!empty_allowed && text[0] == '\0')) return 0;

    for (size_t i = 0; text[i] != '\0'; i++)
        if (!((text[i] >= 'A' && text[i] <= 'Z') || (text[i] >= 'a' && text[i] <= 'z'))) return 0;
    return 1;
}

static int leap_year(int year) {
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

int liver_valid_date(int day, int month, int year) {
    if (year < 1 || month < 1 || month > 12 || day < 1) return 0;
    static const int month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int limit = month_days[month - 1] + (month == 2 && leap_year(year));
    return day <= limit;
}

int liver_parse_date(const char *text, int *day, int *month, int *year) {
    if (text == NULL || day == NULL || month == NULL || year == NULL || strlen(text) != 10 || text[2] != '.' || text[5] != '.') return 0;
    
    for (size_t i = 0; i < 10; i++)
        if (i != 2 && i != 5 && (text[i] < '0' || text[i] > '9')) return 0;
    *day = (text[0] - '0') * 10 + text[1] - '0';
    *month = (text[3] - '0') * 10 + text[4] - '0';
    *year = (text[6] - '0') * 1000 + (text[7] - '0') * 100 + (text[8] - '0') * 10 + text[9] - '0';

    return liver_valid_date(*day, *month, *year);
}

static int split_line(char *line, char **fields, size_t limit) {
    size_t count = 0;
    char *position = line;
    while (*position != '\0') {
        while (isspace((unsigned char)*position)) position++;
        if (*position == '\0') break;
        if (count == limit) return (int)(limit + 1);
        fields[count++] = position;
        while (*position != '\0' && !isspace((unsigned char)*position)) position++;
        if (*position != '\0') *position++ = '\0';
    }

    return (int)count;
}

static int compare_birth(const Liver *first, const Liver *second) {
    if (first->year != second->year) return first->year > second->year ? -1 : 1;
    if (first->month != second->month) return first->month > second->month ? -1 : 1;
    if (first->day != second->day) return first->day > second->day ? -1 : 1;
    int comparison = strcmp(first->surname, second->surname);
    if (comparison != 0) return comparison;

    return strcmp(first->name, second->name);
}

static void liver_item_free(Liver *person) {
    if (person == NULL) return;
    free(person->surname);
    free(person->name);
    free(person->patronymic);
    free(person);
}

static Liver *liver_item_create(const Liver *source) {
    if (source == NULL) return NULL;

    Liver *copy = (Liver *)calloc(1, sizeof(Liver));
    if (copy == NULL) return NULL;

    copy->surname = copy_text(source->surname);
    copy->name = copy_text(source->name);
    copy->patronymic = copy_text(source->patronymic);
    if (copy->surname == NULL || copy->name == NULL || copy->patronymic == NULL) {
        liver_item_free(copy);
        return NULL;
    }

    copy->day = source->day;
    copy->month = source->month;
    copy->year = source->year;
    copy->sex = source->sex;
    copy->income = source->income;

    return copy;
}

static int valid_person(const Liver *person) {
    return person != NULL && latin_word(person->surname, 0) && latin_word(person->name, 0) &&
           latin_word(person->patronymic, 1) && liver_valid_date(person->day, person->month, person->year) &&
           (person->sex == 'M' || person->sex == 'W') && isfinite(person->income) && person->income >= 0.0;
}

Status liver_insert(Liver **head, const Liver *person) {
    if (head == NULL || !valid_person(person)) return STATUS_ARGUMENT;

    Liver *copy = liver_item_create(person);
    if (copy == NULL) return STATUS_MEMORY;

    Liver **position = head;
    while (*position != NULL && compare_birth(*position, copy) <= 0) position = &(*position)->next;
    copy->next = *position;
    *position = copy;
    return STATUS_OK;
}

void liver_free(Liver *head) {
    while (head != NULL) {
        Liver *next = head->next;
        liver_item_free(head);
        head = next;
    }
}

Status liver_clone(const Liver *source, Liver **copy) {
    if (copy == NULL) return STATUS_ARGUMENT;

    *copy = NULL;
    Liver **tail = copy;
    for (const Liver *current = source; current != NULL; current = current->next) {
        Liver *item = liver_item_create(current);
        if (item == NULL) {
            liver_free(*copy);
            *copy = NULL;
            return STATUS_MEMORY;
        }
        *tail = item;
        tail = &item->next;
    }

    return STATUS_OK;
}

Status liver_load(Reader *reader, Liver **head) {
    if (reader == NULL || head == NULL) return STATUS_ARGUMENT;

    *head = NULL;
    char *line = NULL;
    int line_status;
    while ((line_status = reader_line(reader, &line, NULL)) == 1) {
        char *fields[7];
        int count = split_line(line, fields, 7);
        if (count == 0) {
            free(line);
            line = NULL;
            continue;
        }

        Liver person;
        memset(&person, 0, sizeof(Liver));
        int valid = count == 6;
        if (valid) {
            person.surname = fields[0];
            person.name = fields[1];
            person.patronymic = strcmp(fields[2], "-") == 0 ? "" : fields[2];
            valid = liver_parse_date(fields[3], &person.day, &person.month, &person.year) &&
                    strlen(fields[4]) == 1 && (fields[4][0] == 'M' || fields[4][0] == 'W') &&
                    parse_real(fields[5], &person.income);
            if (valid) person.sex = fields[4][0];
            valid = valid && valid_person(&person);
        }

        Status status = valid ? liver_insert(head, &person) : STATUS_NUMBER;
        free(line);
        line = NULL;
        if (status != STATUS_OK) {
            liver_free(*head);
            *head = NULL;
            return status;
        }
    }
    free(line);

    if (line_status == -1) {
        liver_free(*head);
        *head = NULL;
        return STATUS_MEMORY;
    }
    if (line_status == -2) {
        liver_free(*head);
        *head = NULL;
        return STATUS_INPUT;
    }

    return STATUS_OK;
}

static int matches_key(const Liver *person, const char *surname, const char *name, int day, int month, int year) {
    return strcmp(person->surname, surname) == 0 && strcmp(person->name, name) == 0 &&
           person->day == day && person->month == month && person->year == year;
}

Status liver_remove(Liver **head, const char *surname, const char *name, int day, int month, int year) {
    if (head == NULL || surname == NULL || name == NULL) return STATUS_ARGUMENT;

    Liver **position = head;
    while (*position != NULL && !matches_key(*position, surname, name, day, month, year)) position = &(*position)->next;
    if (*position == NULL) return STATUS_NOT_FOUND;

    Liver *removed = *position;
    *position = removed->next;
    liver_item_free(removed);

    return STATUS_OK;
}

Status liver_replace(Liver **head, const char *surname, const char *name, int day, int month, int year, const Liver *replacement) {
    if (head == NULL || surname == NULL || name == NULL || !valid_person(replacement)) return STATUS_ARGUMENT;

    Liver **position = head;
    while (*position != NULL && !matches_key(*position, surname, name, day, month, year)) position = &(*position)->next;
    if (*position == NULL) return STATUS_NOT_FOUND;

    Liver *copy = liver_item_create(replacement);
    if (copy == NULL) return STATUS_MEMORY;

    Liver *old = *position;
    *position = old->next;
    liver_item_free(old);
    Liver **insert_position = head;
    while (*insert_position != NULL && compare_birth(*insert_position, copy) <= 0) insert_position = &(*insert_position)->next;
    copy->next = *insert_position;
    *insert_position = copy;

    return STATUS_OK;
}

void liver_print(const Liver *head) {
    if (head == NULL) printf("No residents\n");
    for (const Liver *person = head; person != NULL; person = person->next)
        printf("%s %s %s | %02d.%02d.%04d | %c | %.2f\n", person->surname, person->name,
               person->patronymic, person->day, person->month, person->year, person->sex, person->income);
}

Status liver_save(const Liver *head, const char *path) {
    if (path == NULL || path[0] == '\0') return STATUS_ARGUMENT;
    FILE *file = fopen(path, "w");
    if (file == NULL) return STATUS_OUTPUT;

    Status status = STATUS_OK;
    for (const Liver *person = head; person != NULL; person = person->next) {
        if (fprintf(file, "%s %s %s %02d.%02d.%04d %c %.17g\n", person->surname, person->name,
                    person->patronymic[0] == '\0' ? "-" : person->patronymic,
                    person->day, person->month, person->year, person->sex, person->income) < 0) {
            status = STATUS_OUTPUT;
            break;
        }
    }

    if (fclose(file) != 0) status = STATUS_OUTPUT;
    return status;
}