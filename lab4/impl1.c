#include "contracts.h"
#include <math.h>

float cos_derivative(float a, float dx) {
    return (cosf(a + dx) - cosf(a)) / dx;
}

float pi(int k) {
    float sum = 0.0f;
    for (int i = 0; i < k; i++) {
        float term = 1.0f / (2.0f * i + 1.0f);
        if (i % 2 == 0) sum += term;
        else sum -= term;
    }
    return 4.0f * sum;
}