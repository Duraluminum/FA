#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>
#include "algorithms.h"


static int parse_double_value(const char *text, double *value) {
    if (text == NULL || value == NULL || text[0] == '\0' || isspace((unsigned char)text[0])) return 0;

    char *end = NULL;
    double parsed = strtod(text, &end);
    if (end == text || *end != '\0' || !isfinite(parsed)) return 0;

    *value = parsed;
    return 1;
}

static int parse_int_value(const char *text, int *value) {
    if (text == NULL || value == NULL || text[0] == '\0') return 0;

    size_t position = 0;
    int negative = 0;
    if (text[position] == '+' || text[position] == '-') {
        negative = text[position] == '-';
        position++;
    }
    if (text[position] == '\0') return 0;

    unsigned long long limit = negative ? (unsigned long long)INT_MAX + 1ULL : (unsigned long long)INT_MAX;
    unsigned long long number = 0;
    for (; text[position] != '\0'; position++) {
        if (text[position] < '0' || text[position] > '9') return 0;
        unsigned int digit = (unsigned int)(text[position] - '0');
        if (number > (limit - digit) / 10ULL) return 0;
        number = number * 10ULL + digit;
    }

    if (negative) {
        if (number == (unsigned long long)INT_MAX + 1ULL) *value = INT_MIN;
        else *value = -(int)number;
    } else *value = (int)number;
    return 1;
}

static Status print_error(Status status) {
    const char *message;

    switch (status) {
        case STATUS_ARGUMENT:
            message = "Invalid arguments. Usage: task6.out -p <epsilon> <count> <x1> <y1> ... | -v <x> <degree> <c0> ... | -k <base> <count> <numbers...> | -g <count> <values...> | -e <base> <exponent> | -b <left> <right> <epsilon> <sqrt2|sine|cosine>";
            break;
        case STATUS_VALUE:
            message = "Invalid value or argument count";
            break;
        case STATUS_MEMORY:
            message = "Memory allocation error";
            break;
        case STATUS_MATH:
            message = "Mathematical calculation error";
            break;
        case STATUS_NO_ROOT:
            message = "The interval does not contain a bracketed root";
            break;
        default:
            message = "Unknown error";
            break;
    }

    if (fprintf(stderr, "Error: %s\n", message) < 0) return STATUS_OUTPUT;
    return status;
}

static double equation_sqrt2(double x) {
    return x * x - 2.0;
}

static double equation_sine(double x) {
    return sin(x) - 0.5;
}

static double equation_cosine(double x) {
    return cos(x) - x;
}

static int run_polygon(int argc, char *argv[]) {
    int count;
    double epsilon;
    if (argc < 4 || !parse_double_value(argv[2], &epsilon) || epsilon <= 0.0
        || !parse_int_value(argv[3], &count) || count < 3
        || (size_t)count > ((size_t)argc - 4U) / 2U
        || (size_t)argc != 4U + 2U * (size_t)count) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    if ((size_t)count > SIZE_MAX / (2U * sizeof(double))) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    double *coordinates = (double *)malloc(2U * (size_t)count * sizeof(double));
    if (coordinates == NULL) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    for (int i = 0; i < count * 2; i++) {
        if (!parse_double_value(argv[4 + i], &coordinates[i])) {
            free(coordinates);
            print_error(STATUS_VALUE);
            return 1;
        }
    }

    int result = 0;
    Status status = polygon_is_convex_array(epsilon, count, &result, coordinates);
    free(coordinates);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    printf("Polygon is %sconvex.\n", result ? "" : "not ");
    return 0;
}

static int run_polynomial(int argc, char *argv[]) {
    int degree;
    double x;
    if (argc < 5 || !parse_double_value(argv[2], &x)
        || !parse_int_value(argv[3], &degree) || degree < 0
        || (size_t)degree + 5U != (size_t)argc) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    if ((size_t)degree + 1U > SIZE_MAX / sizeof(double)) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    double *coefficients = (double *)malloc(((size_t)degree + 1U) * sizeof(double));
    if (coefficients == NULL) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    for (int i = 0; i <= degree; i++) {
        if (!parse_double_value(argv[4 + i], &coefficients[i])) {
            free(coefficients);
            print_error(STATUS_VALUE);
            return 1;
        }
    }

    double result;
    Status status = polynomial_value_array(x, degree, &result, coefficients);
    free(coefficients);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    printf("Polynomial value: %.15g\n", result);
    return 0;
}

static int run_kaprekar(int argc, char *argv[]) {
    int base;
    int count;
    if (argc < 4 || !parse_int_value(argv[2], &base) || base < 2 || base > 36
        || !parse_int_value(argv[3], &count) || count <= 0
        || (size_t)count + 4U != (size_t)argc) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    if ((size_t)count > SIZE_MAX / sizeof(char *)) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    const char **values = (const char **)malloc((size_t)count * sizeof(char *));
    if (values == NULL) {
        print_error(STATUS_MEMORY);
        return 1;
    }
    for (int i = 0; i < count; i++) values[i] = argv[4 + i];

    char **numbers = NULL;
    size_t result_count = 0;
    Status status = find_kaprekar_array(base, (size_t)count, &numbers, &result_count, values);
    free(values);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    if (result_count == 0) printf("No Kaprekar numbers were found.\n");
    else {
        printf("Kaprekar numbers: ");
        for (size_t i = 0; i < result_count; i++) {
            printf("%s%s", i == 0 ? "" : " ", numbers[i]);
            free(numbers[i]);
        }
        printf("\n");
    }
    free(numbers);
    return 0;
}

static int run_geometric_mean(int argc, char *argv[]) {
    int count;
    if (argc < 3 || !parse_int_value(argv[2], &count) || count <= 0
        || (size_t)count + 3U != (size_t)argc) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    if ((size_t)count > SIZE_MAX / sizeof(double)) {
        print_error(STATUS_MEMORY);
        return 1;
    }

    double *values = (double *)malloc((size_t)count * sizeof(double));
    if (values == NULL) {
        print_error(STATUS_MEMORY);
        return 1;
    }
    for (int i = 0; i < count; i++) {
        if (!parse_double_value(argv[3 + i], &values[i])) {
            free(values);
            print_error(STATUS_VALUE);
            return 1;
        }
    }

    double result;
    Status status = geometric_mean_array(&result, count, values);
    free(values);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    printf("Geometric mean: %.15g\n", result);
    return 0;
}

static int run_power(int argc, char *argv[]) {
    double base;
    int exponent;
    if (argc != 4 || !parse_double_value(argv[2], &base) || !parse_int_value(argv[3], &exponent)) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    double result;
    Status status = fast_power(base, exponent, &result);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    printf("Power: %.15g\n", result);
    return 0;
}

static int run_bisection(int argc, char *argv[]) {
    double left, right, epsilon;
    if (argc != 6 || !parse_double_value(argv[2], &left)
        || !parse_double_value(argv[3], &right)
        || !parse_double_value(argv[4], &epsilon)) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    MathFunction function = NULL;
    if (strcmp(argv[5], "sqrt2") == 0) function = equation_sqrt2;
    else if (strcmp(argv[5], "sine") == 0) function = equation_sine;
    else if (strcmp(argv[5], "cosine") == 0) function = equation_cosine;
    else {
        print_error(STATUS_VALUE);
        return 1;
    }

    double root;
    Status status = bisection(left, right, epsilon, function, &root);
    if (status != STATUS_OK) {
        print_error(status);
        return 1;
    }

    printf("Root: %.15g\n", root);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argv[1] == NULL || strlen(argv[1]) != 2
        || (argv[1][0] != '-' && argv[1][0] != '/')) {
        print_error(STATUS_ARGUMENT);
        return 1;
    }

    switch (argv[1][1]) {
        case 'p':
            return run_polygon(argc, argv);
        case 'v':
            return run_polynomial(argc, argv);
        case 'k':
            return run_kaprekar(argc, argv);
        case 'g':
            return run_geometric_mean(argc, argv);
        case 'e':
            return run_power(argc, argv);
        case 'b':
            return run_bisection(argc, argv);
        default:
            print_error(STATUS_ARGUMENT);
            return 1;
    }
}