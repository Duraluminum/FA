#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <stdint.h>
#include <limits.h>
#include "algorithms.h"


static int digit_value(int value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'z') return value - 'a' + 10;
    if (value >= 'A' && value <= 'Z') return value - 'A' + 10;
    return -1;
}

static char digit_symbol(int value) {
    if (value < 10) return (char)('0' + value);
    return (char)('A' + value - 10);
}

typedef struct {
    long double x;
    long double y;
} Point;

static long double cross_product(Point first, Point second, Point third) {
    long double first_x = second.x - first.x;
    long double first_y = second.y - first.y;
    long double second_x = third.x - second.x;
    long double second_y = third.y - second.y;
    return first_x * second_y - first_y * second_x;
}

static int orientation_sign(Point first, Point second, Point third, long double epsilon) {
    long double value = cross_product(first, second, third);
    long double dx1 = second.x - first.x;
    long double dy1 = second.y - first.y;
    long double dx2 = third.x - second.x;
    long double dy2 = third.y - second.y;
    long double scale = fmaxl(1.0L, fabsl(dx1 * dy2) + fabsl(dy1 * dx2));
    if (fabsl(value) <= epsilon * scale) return 0;
    return value > 0.0L ? 1 : -1;
}

static int point_on_segment(Point first, Point second, Point point, long double epsilon) {
    long double scale_x = fmaxl(1.0L, fmaxl(fabsl(first.x), fmaxl(fabsl(second.x), fabsl(point.x))));
    long double scale_y = fmaxl(1.0L, fmaxl(fabsl(first.y), fmaxl(fabsl(second.y), fabsl(point.y))));
    return point.x >= fminl(first.x, second.x) - epsilon * scale_x
        && point.x <= fmaxl(first.x, second.x) + epsilon * scale_x
        && point.y >= fminl(first.y, second.y) - epsilon * scale_y
        && point.y <= fmaxl(first.y, second.y) + epsilon * scale_y;
}

static int segments_intersect(Point a, Point b, Point c, Point d, long double epsilon) {
    int first = orientation_sign(a, b, c, epsilon);
    int second = orientation_sign(a, b, d, epsilon);
    int third = orientation_sign(c, d, a, epsilon);
    int fourth = orientation_sign(c, d, b, epsilon);

    if (first != 0 && second != 0 && third != 0 && fourth != 0)
        return first != second && third != fourth;
    if (first == 0 && point_on_segment(a, b, c, epsilon)) return 1;
    if (second == 0 && point_on_segment(a, b, d, epsilon)) return 1;
    if (third == 0 && point_on_segment(c, d, a, epsilon)) return 1;
    if (fourth == 0 && point_on_segment(c, d, b, epsilon)) return 1;
    return 0;
}

Status polygon_is_convex_array(double epsilon, int count, int *result, const double *coordinates) {
    if (result == NULL || coordinates == NULL) return STATUS_ARGUMENT;
    *result = 0;
    if (!isfinite(epsilon) || epsilon <= 0.0 || count < 3) return STATUS_VALUE;
    if ((size_t)count > SIZE_MAX / sizeof(Point)) return STATUS_MEMORY;

    Point *points = (Point *)malloc((size_t)count * sizeof(Point));
    if (points == NULL) return STATUS_MEMORY;

    for (int i = 0; i < count; i++) {
        double x = coordinates[2 * (size_t)i];
        double y = coordinates[2 * (size_t)i + 1];
        if (!isfinite(x) || !isfinite(y)) {
            free(points);
            return STATUS_VALUE;
        }

        points[i].x = (long double)x;
        points[i].y = (long double)y;
    }

    long double area_twice = 0.0L;
    int turn_sign = 0;
    for (int i = 0; i < count; i++) {
        int next = (i + 1) % count;
        if (fabsl(points[i].x - points[next].x) <= (long double)epsilon
            && fabsl(points[i].y - points[next].y) <= (long double)epsilon) {
            free(points);
            return STATUS_VALUE;
        }
        area_twice += points[i].x * points[next].y - points[next].x * points[i].y;

        int sign = orientation_sign(points[i], points[next], points[(i + 2) % count], (long double)epsilon);
        if (sign != 0) {
            if (turn_sign == 0) turn_sign = sign;
            else if (turn_sign != sign) {
                free(points);
                return STATUS_OK;
            }
        }
    }

    long double coordinate_scale = 1.0L;
    for (int i = 0; i < count; i++) {
        coordinate_scale = fmaxl(coordinate_scale, fabsl(points[i].x));
        coordinate_scale = fmaxl(coordinate_scale, fabsl(points[i].y));
    }
    if (fabsl(area_twice) <= (long double)epsilon * coordinate_scale * coordinate_scale || turn_sign == 0) {
        free(points);
        return STATUS_OK;
    }

    for (int i = 0; i < count; i++) {
        int i_next = (i + 1) % count;
        for (int j = i + 1; j < count; j++) {
            int j_next = (j + 1) % count;
            if (i == j || i_next == j || j_next == i) continue;
            if (segments_intersect(points[i], points[i_next], points[j], points[j_next], (long double)epsilon)) {
                free(points);
                return STATUS_OK;
            }
        }
    }

    *result = 1;
    free(points);
    return STATUS_OK;
}

Status polygon_is_convex(double epsilon, int count, int *result, ...) {
    if (result == NULL) return STATUS_ARGUMENT;
    *result = 0;
    if (!isfinite(epsilon) || epsilon <= 0.0 || count < 3) return STATUS_VALUE;
    if ((size_t)count > SIZE_MAX / (2 * sizeof(double))) return STATUS_MEMORY;

    double *coordinates = (double *)malloc((size_t)count * 2 * sizeof(double));
    if (coordinates == NULL) return STATUS_MEMORY;

    va_list arguments;
    va_start(arguments, result);
    for (size_t i = 0; i < (size_t)count * 2U; i++) coordinates[i] = va_arg(arguments, double);
    va_end(arguments);

    Status status = polygon_is_convex_array(epsilon, count, result, coordinates);
    free(coordinates);
    return status;
}

Status polynomial_value_array(double x, int degree, double *result, const double *coefficients) {
    if (result == NULL || coefficients == NULL) return STATUS_ARGUMENT;
    if (!isfinite(x) || degree < 0) return STATUS_VALUE;

    long double value = (long double)coefficients[0];
    if (!isfinite(coefficients[0])) return STATUS_VALUE;

    for (int i = 0; i < degree; i++) {
        if (!isfinite(coefficients[i + 1])) return STATUS_VALUE;
        value = value * (long double)x + (long double)coefficients[i + 1];
        if (!isfinite(value) || fabsl(value) > (long double)HUGE_VAL) return STATUS_MATH;
    }

    *result = (double)value;
    return isfinite(*result) ? STATUS_OK : STATUS_MATH;
}

Status polynomial_value(double x, int degree, double *result, ...) {
    if (result == NULL) return STATUS_ARGUMENT;
    if (!isfinite(x) || degree < 0) return STATUS_VALUE;
    if ((size_t)degree + 1 > SIZE_MAX / sizeof(double)) return STATUS_MEMORY;

    double *coefficients = (double *)malloc(((size_t)degree + 1) * sizeof(double));
    if (coefficients == NULL) return STATUS_MEMORY;

    va_list arguments;
    va_start(arguments, result);
    for (int i = 0; i <= degree; i++) coefficients[i] = va_arg(arguments, double);
    va_end(arguments);

    Status status = polynomial_value_array(x, degree, result, coefficients);
    free(coefficients);
    return status;
}

static Status kaprekar_check(const char *text, int base, int *is_kaprekar, char **normalized) {
    if (text == NULL || is_kaprekar == NULL || normalized == NULL) return STATUS_ARGUMENT;
    *is_kaprekar = 0;
    *normalized = NULL;

    size_t original_length = strlen(text);
    if (original_length == 0 || original_length > (SIZE_MAX - 2) / 2) return STATUS_VALUE;

    size_t first_nonzero = 0;
    while (first_nonzero + 1 < original_length && text[first_nonzero] == '0') first_nonzero++;
    size_t length = original_length - first_nonzero;
    if (length > (SIZE_MAX - 1) / 2) return STATUS_MEMORY;

    unsigned char *number = (unsigned char *)malloc(length);
    unsigned char *square = (unsigned char *)calloc(length * 2 + 1, sizeof(unsigned char));
    if (number == NULL || square == NULL) {
        free(number);
        free(square);
        return STATUS_MEMORY;
    }

    for (size_t i = 0; i < length; i++) {
        int digit = digit_value((unsigned char)text[first_nonzero + length - i - 1]);
        if (digit < 0 || digit >= base) {
            free(number);
            free(square);
            return STATUS_VALUE;
        }
        number[i] = (unsigned char)digit;
    }

    for (size_t i = 0; i < length; i++) {
        unsigned int carry = 0;
        for (size_t j = 0; j < length; j++) {
            size_t position = i + j;
            unsigned int current = (unsigned int)square[position]
                + (unsigned int)number[i] * (unsigned int)number[j] + carry;
            square[position] = (unsigned char)(current % (unsigned int)base);
            carry = current / (unsigned int)base;
        }
        size_t position = i + length;
        while (carry > 0 && position < length * 2 + 1) {
            unsigned int current = (unsigned int)square[position] + carry;
            square[position] = (unsigned char)(current % (unsigned int)base);
            carry = current / (unsigned int)base;
            position++;
        }
        if (carry > 0) {
            free(number);
            free(square);
            return STATUS_MATH;
        }
    }

    size_t square_length = length * 2 + 1;
    while (square_length > 1 && square[square_length - 1] == 0) square_length--;

    unsigned char *sum = (unsigned char *)calloc(length + 1, sizeof(unsigned char));
    if (sum == NULL) {
        free(number);
        free(square);
        return STATUS_MEMORY;
    }

    unsigned int carry = 0;
    for (size_t i = 0; i < length; i++) {
        unsigned int right = i < square_length ? square[i] : 0U;
        unsigned int left = i + length < square_length ? square[i + length] : 0U;
        unsigned int current = right + left + carry;
        sum[i] = (unsigned char)(current % (unsigned int)base);
        carry = current / (unsigned int)base;
    }
    sum[length] = (unsigned char)carry;

    int equal = carry == 0;
    for (size_t i = 0; i < length && equal; i++) {
        if (sum[i] != number[i]) equal = 0;
    }

    if (equal) {
        char *copy = (char *)malloc(length + 1);
        if (copy == NULL) {
            free(number);
            free(square);
            free(sum);
            return STATUS_MEMORY;
        }
        
        for (size_t i = 0; i < length; i++) copy[i] = digit_symbol(number[length - i - 1]);
        copy[length] = '\0';
        *normalized = copy;
        *is_kaprekar = 1;
    }

    free(number);
    free(square);
    free(sum);
    return STATUS_OK;
}

Status find_kaprekar_array(int base, size_t count, char ***numbers, size_t *result_count, const char *const *values) {
    if (numbers == NULL || result_count == NULL || (count > 0 && values == NULL)) return STATUS_ARGUMENT;
    *numbers = NULL;
    *result_count = 0;
    if (base < 2 || base > 36) return STATUS_VALUE;
    if (count == 0) return STATUS_OK;
    if (count > SIZE_MAX / sizeof(char *)) return STATUS_MEMORY;

    char **found = (char **)calloc(count, sizeof(char *));
    if (found == NULL) return STATUS_MEMORY;

    Status status = STATUS_OK;
    size_t found_count = 0;
    for (size_t i = 0; i < count; i++) {
        int is_kaprekar = 0;
        char *normalized = NULL;
        status = kaprekar_check(values[i], base, &is_kaprekar, &normalized);
        if (status != STATUS_OK) {
            free(normalized);
            break;
        }
        if (is_kaprekar) found[found_count++] = normalized;
    }

    if (status != STATUS_OK) {
        for (size_t i = 0; i < found_count; i++) free(found[i]);
        free(found);
        return status;
    }

    if (found_count == 0) {
        free(found);
        found = NULL;
    }
    *numbers = found;
    *result_count = found_count;
    return STATUS_OK;
}

Status find_kaprekar(int base, size_t count, char ***numbers, size_t *result_count, ...) {
    if (numbers == NULL || result_count == NULL) return STATUS_ARGUMENT;
    *numbers = NULL;
    *result_count = 0;
    if (base < 2 || base > 36) return STATUS_VALUE;
    if (count == 0) return find_kaprekar_array(base, count, numbers, result_count, NULL);
    if (count > SIZE_MAX / sizeof(char *)) return STATUS_MEMORY;

    const char **values = (const char **)malloc(count * sizeof(char *));
    if (values == NULL) return STATUS_MEMORY;

    va_list arguments;
    va_start(arguments, result_count);
    for (size_t i = 0; i < count; i++) values[i] = va_arg(arguments, const char *);
    va_end(arguments);

    Status status = find_kaprekar_array(base, count, numbers, result_count, values);
    free(values);
    return status;
}

Status geometric_mean_array(double *result, int count, const double *values) {
    if (result == NULL || values == NULL) return STATUS_ARGUMENT;
    if (count <= 0) return STATUS_VALUE;

    long double logarithm_sum = 0.0L;
    int has_zero = 0;

    for (int i = 0; i < count; i++) {
        double value = values[i];
        if (!isfinite(value) || value < 0.0) return STATUS_VALUE;
        if (value == 0.0) has_zero = 1;
        else logarithm_sum += logl((long double)value);
    }

    if (has_zero) {
        *result = 0.0;
        return STATUS_OK;
    }

    long double mean = expl(logarithm_sum / (long double)count);
    if (!isfinite(mean) || mean > (long double)HUGE_VAL) return STATUS_MATH;
    *result = (double)mean;
    return isfinite(*result) ? STATUS_OK : STATUS_MATH;
}

Status geometric_mean(double *result, int count, ...) {
    if (result == NULL) return STATUS_ARGUMENT;
    if (count <= 0 || (size_t)count > SIZE_MAX / sizeof(double)) return STATUS_VALUE;

    double *values = (double *)malloc((size_t)count * sizeof(double));
    if (values == NULL) return STATUS_MEMORY;

    va_list arguments;
    va_start(arguments, count);
    for (int i = 0; i < count; i++) values[i] = va_arg(arguments, double);
    va_end(arguments);

    Status status = geometric_mean_array(result, count, values);
    free(values);
    return status;
}

static Status power_recursive(long double base, unsigned int exponent, long double *result) {
    if (result == NULL) return STATUS_ARGUMENT;
    if (exponent == 0U) {
        *result = 1.0L;
        return STATUS_OK;
    }

    long double half;
    Status status = power_recursive(base, exponent / 2U, &half);
    if (status != STATUS_OK) return status;

    long double value = half * half;
    if (exponent % 2U != 0U) value *= base;
    if (!isfinite(value)) return STATUS_MATH;

    *result = value;
    return STATUS_OK;
}

Status fast_power(double base, int exponent, double *result) {
    if (result == NULL) return STATUS_ARGUMENT;
    if (!isfinite(base)) return STATUS_VALUE;
    if (base == 0.0 && exponent < 0) return STATUS_VALUE;

    unsigned int magnitude;
    if (exponent < 0) magnitude = (unsigned int)(-(exponent + 1)) + 1U;
    else magnitude = (unsigned int)exponent;

    long double value;
    Status status = power_recursive((long double)base, magnitude, &value);
    if (status != STATUS_OK) return status;
    if (exponent < 0) value = 1.0L / value;
    if (!isfinite(value) || fabsl(value) > (long double)HUGE_VAL) return STATUS_MATH;

    *result = (double)value;
    return isfinite(*result) ? STATUS_OK : STATUS_MATH;
}

Status bisection(double left, double right, double epsilon, MathFunction function, double *root) {
    if (function == NULL || root == NULL) return STATUS_ARGUMENT;
    if (!isfinite(left) || !isfinite(right) || !isfinite(epsilon) || epsilon <= 0.0 || left >= right) return STATUS_VALUE;

    double f_left = function(left);
    double f_right = function(right);
    if (!isfinite(f_left) || !isfinite(f_right)) return STATUS_MATH;
    if (fabs(f_left) <= epsilon) {
        *root = left;
        return STATUS_OK;
    }
    if (fabs(f_right) <= epsilon) {
        *root = right;
        return STATUS_OK;
    }
    if ((f_left < 0.0 && f_right < 0.0) || (f_left > 0.0 && f_right > 0.0)) return STATUS_NO_ROOT;

    for (int iteration = 0; iteration < 10000; iteration++) {
        double middle = left + (right - left) / 2.0;
        double f_middle = function(middle);
        if (!isfinite(middle) || !isfinite(f_middle)) return STATUS_MATH;
        if (fabs(right - left) / 2.0 <= epsilon || fabs(f_middle) <= epsilon * 0.25) {
            *root = middle;
            return STATUS_OK;
        }
        if ((f_left < 0.0 && f_middle > 0.0) || (f_left > 0.0 && f_middle < 0.0)) {
            right = middle;
        } else {
            left = middle;
            f_left = f_middle;
        }
    }
    return STATUS_MATH;
}