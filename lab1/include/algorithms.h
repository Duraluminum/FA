#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <stddef.h>


typedef enum {
    STATUS_OK = 0,
    STATUS_ARGUMENT,
    STATUS_VALUE,
    STATUS_MEMORY,
    STATUS_MATH,
    STATUS_NO_ROOT,
    STATUS_OUTPUT
} Status;

typedef double (*MathFunction)(double);

Status polygon_is_convex(double epsilon, int count, int *result, ...);
Status polygon_is_convex_array(double epsilon, int count, int *result, const double *coordinates);
Status polynomial_value(double x, int degree, double *result, ...);
Status polynomial_value_array(double x, int degree, double *result, const double *coefficients);
Status find_kaprekar(int base, size_t count, char ***numbers, size_t *result_count, ...);
Status find_kaprekar_array(int base, size_t count, char ***numbers, size_t *result_count, const char *const *values);
Status geometric_mean(double *result, int count, ...);
Status geometric_mean_array(double *result, int count, const double *values);
Status fast_power(double base, int exponent, double *result);
Status bisection(double left, double right, double epsilon, MathFunction function, double *root);

#endif