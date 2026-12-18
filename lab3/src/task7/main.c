#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <sys/stat.h>
#include "residents.h"


static int same_file_name(const char *first, const char *second) {
    if (first == NULL || second == NULL) return 0;
    if (strcmp(first, second) == 0) return 1;
    struct stat a, b;
    return stat(first, &a) == 0 && stat(second, &b) == 0 &&
           a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

static Status print_error(Status status) {
    const char *message;
    switch (status) {
        case STATUS_ARGUMENT: message = "Invalid function argument"; break;
        case STATUS_MEMORY: message = "Memory allocation error"; break;
        case STATUS_INPUT: message = "Input error"; break;
        case STATUS_NUMBER: message = "Invalid number or resident data"; break;
        case STATUS_OUTPUT: message = "Output error"; break;
        case STATUS_OPEN: message = "File opening error"; break;
        case STATUS_NOT_FOUND: message = "Resident not found"; break;
        case STATUS_OVERFLOW: message = "Numeric overflow"; break;
        default: message = "Unknown error"; break;
    }
    if (fprintf(stderr, "%s\n", message) < 0) return STATUS_OUTPUT;
    return status;
}

static int console_line(Reader *reader, const char *prompt, char **text) {
    if (reader == NULL || prompt == NULL || text == NULL) return 0;

    if (printf("%s", prompt) < 0 || fflush(stdout) != 0) return 0;

    return reader_line(reader, text, NULL) == 1;
}

static int read_choice(Reader *reader, const char *prompt, int minimum, int maximum, int *value) {
    if (reader == NULL || prompt == NULL || value == NULL || minimum > maximum) return -2;

    char *text = NULL;
    uint64_t number;

    if (printf("%s", prompt) < 0 || fflush(stdout) != 0) return -2;

    int read_status = reader_line(reader, &text, NULL);
    if (read_status != 1) return read_status == 0 ? -1 : -2;

    int valid = parse_unsigned(text, &number) && number >= (uint64_t)minimum && number <= (uint64_t)maximum;
    free(text);

    if (!valid) return 0;

    *value = (int)number;
    return 1;
}

static int read_person(Reader *reader, Liver *person) {
    memset(person, 0, sizeof(Liver));
    char *surname = NULL, *name = NULL, *patronymic = NULL, *date = NULL, *sex = NULL, *income = NULL;
    int valid = console_line(reader, "Surname (Latin letters): ", &surname) &&
                console_line(reader, "Name (Latin letters): ", &name) &&
                console_line(reader, "Patronymic (empty if absent): ", &patronymic) &&
                console_line(reader, "Birth date (dd.mm.yyyy): ", &date) &&
                console_line(reader, "Sex (M/W): ", &sex) &&
                console_line(reader, "Monthly income: ", &income);

    if (valid) {
        person->surname = surname;
        person->name = name;
        person->patronymic = patronymic;
        valid = strlen(sex) == 1 && (sex[0] == 'M' || sex[0] == 'W') &&
                liver_parse_date(date, &person->day, &person->month, &person->year) &&
                parse_real(income, &person->income);
        if (valid) person->sex = sex[0];
        valid = valid && person->income >= 0.0;
    }

    free(date);
    free(sex);
    free(income);

    if (!valid) {
        free(surname);
        free(name);
        free(patronymic);
        memset(person, 0, sizeof(Liver));
        return 0;
    }

    return 1;
}

static void undo_stack_free(UndoStack *stack, size_t keep_index) {
    if (stack == NULL) return;

    for (size_t i = 0; i < stack->count; i++)
        if (i != keep_index) liver_free(stack->states[i]);
    free(stack->states);
    memset(stack, 0, sizeof(UndoStack));
}

static int undo_save_state(UndoStack *stack, const Liver *head) {
    if (stack == NULL) return 0;

    Liver *snapshot = NULL;
    if (liver_clone(head, &snapshot) != STATUS_OK) return 0;
    if (stack->count == stack->capacity) {
        size_t next = stack->capacity == 0 ? 4 : stack->capacity * 2;
        if (next < stack->capacity || next > SIZE_MAX / sizeof(Liver *)) {
            liver_free(snapshot);
            return 0;
        }

        Liver **new_states = (Liver **)realloc(stack->states, next * sizeof(Liver *));
        if (new_states == NULL) {
            liver_free(snapshot);
            return 0;
        }
        
        stack->states = new_states;
        stack->capacity = next;
    }

    stack->states[stack->count++] = snapshot;
    return 1;
}

static void free_person_input(Liver *person) {
    free(person->surname);
    free(person->name);
    free(person->patronymic);
    memset(person, 0, sizeof(Liver));
}

static int read_key(Reader *reader, char **surname, char **name, int *day, int *month, int *year) {
    char *date = NULL;
    int valid = console_line(reader, "Surname: ", surname) && console_line(reader, "Name: ", name) &&
                console_line(reader, "Birth date (dd.mm.yyyy): ", &date);
    if (valid) valid = liver_parse_date(date, day, month, year);
    free(date);
    if (!valid) {
        free(*surname);
        free(*name);
        *surname = NULL;
        *name = NULL;
    }

    return valid;
}

static void search_people(const Liver *head, Reader *reader) {
    int field;
    int field_status = read_choice(reader, "Search by: 1 surname, 2 name, 3 patronymic, 4 sex: ", 1, 4, &field);
    if (field_status < 0) return;
    if (field_status == 0) {
        printf("Invalid search field\n");
        return;
    }

    char *value = NULL;
    if (!console_line(reader, "Search value: ", &value)) {
        free(value);
        printf("Invalid search value\n");
        return;
    }

    int found = 0;
    for (const Liver *person = head; person != NULL; person = person->next) {
        int match = field == 1 ? strcmp(person->surname, value) == 0 :
                    field == 2 ? strcmp(person->name, value) == 0 :
                    field == 3 ? strcmp(person->patronymic, value) == 0 :
                                 (strlen(value) == 1 && person->sex == value[0]);
        if (match) {
            Liver copy = *person;
            copy.next = NULL;
            liver_print(&copy);
            found = 1;
        }
    }

    if (!found) printf("Resident not found\n");
    free(value);
}

static int undo_changes(Liver **head, UndoStack *stack) {
    if (stack->count < 2) {
        printf("There are not enough modifications to undo floor(N/2) changes.\n");
        return 0;
    }
    
    size_t undo_count = stack->count / 2;
    size_t target = stack->count - undo_count;
    Liver *restored = stack->states[target];
    liver_free(*head);
    *head = restored;
    undo_stack_free(stack, target);
    printf("Undone modifications: %zu\n", undo_count);
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 2 || argv[1][0] == '\0') {
        fprintf(stderr, "Invalid arguments. Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (file == NULL) {
        print_error(STATUS_OPEN);
        return 1;
    }

    Reader file_reader;
    reader_init(&file_reader, file);
    Liver *head = NULL;
    Status status = liver_load(&file_reader, &head);
    if (fclose(file) != 0 && status == STATUS_OK) status = STATUS_INPUT;
    if (status != STATUS_OK) {
        print_error(status);
        liver_free(head);
        return 1;
    }

    UndoStack undo;
    memset(&undo, 0, sizeof(undo));
    Reader console;
    reader_init(&console, stdin);
    for (;;) {
        printf("\n1 Show residents\n2 Search resident\n3 Add resident\n4 Edit resident\n5 Delete resident\n6 Save to file\n7 Undo floor(N/2) changes\n0 Exit\n");
        int choice;
        int choice_status = read_choice(&console, "Choice: ", 0, 7, &choice);
        if (choice_status < 0) break;
        if (choice_status == 0) {
            printf("Invalid menu item\n");
            continue;
        }
        if (choice == 0) break;
        if (choice == 1) {
            liver_print(head);
        } else if (choice == 2) {
            search_people(head, &console);
        } else if (choice == 3) {
            Liver person;
            if (!read_person(&console, &person)) {
                printf("Invalid resident data\n");
                continue;
            }
            if (!undo_save_state(&undo, head)) {
                free_person_input(&person);
                printf("Cannot save undo state\n");
                continue;
            }

            status = liver_insert(&head, &person);
            free_person_input(&person);
            if (status != STATUS_OK) {
                liver_free(undo.states[--undo.count]);
                print_error(status);
            } else printf("Resident added\n");
        } else if (choice == 4) {
            char *surname = NULL, *name = NULL;
            int day, month, year;
            if (!read_key(&console, &surname, &name, &day, &month, &year)) {
                printf("Invalid resident key\n");
                continue;
            }

            Liver replacement;
            if (!read_person(&console, &replacement)) {
                free(surname);
                free(name);
                printf("Invalid replacement data\n");
                continue;
            }
            if (!undo_save_state(&undo, head)) {
                free(surname);
                free(name);
                free_person_input(&replacement);
                printf("Cannot save undo state\n");
                continue;
            }

            status = liver_replace(&head, surname, name, day, month, year, &replacement);
            free(surname);
            free(name);
            free_person_input(&replacement);
            if (status != STATUS_OK) {
                liver_free(undo.states[--undo.count]);
                print_error(status);
            } else printf("Resident updated\n");
        } else if (choice == 5) {
            char *surname = NULL, *name = NULL;
            int day, month, year;
            if (!read_key(&console, &surname, &name, &day, &month, &year)) {
                printf("Invalid resident key\n");
                continue;
            }
            if (!undo_save_state(&undo, head)) {
                free(surname);
                free(name);
                printf("Cannot save undo state\n");
                continue;
            }

            status = liver_remove(&head, surname, name, day, month, year);
            free(surname);
            free(name);
            if (status != STATUS_OK) {
                liver_free(undo.states[--undo.count]);
                print_error(status);
            } else printf("Resident deleted\n");
        } else if (choice == 6) {
            char *path = NULL;
            if (!console_line(&console, "Output file path: ", &path)) {
                free(path);
                printf("Invalid path\n");
                continue;
            }

            if (same_file_name(argv[1], path)) status = STATUS_ARGUMENT;
            else status = liver_save(head, path);
            free(path);
            if (status != STATUS_OK) print_error(status);
            else printf("Residents saved\n");
        } else if (choice == 7) {
            undo_changes(&head, &undo);
        }
    }

    undo_stack_free(&undo, SIZE_MAX);
    liver_free(head);

    return 0;
}