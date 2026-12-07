#include "contracts.h"
#include <math.h>

float cos_derivative(float a, float dx) {
    return (cosf(a + dx) - cosf(a - dx)) / (2.0f * dx);
}

float pi(int k) {
    float prod = 1.0f;
    for (int i = 1; i <= k; i++) {
        float num = 4.0f * i * i;
        float den = num - 1.0f;
        prod *= num / den;
    }
    return 2.0f * prod;
}