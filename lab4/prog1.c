#include <stdio.h>
#include "contracts.h"

int main() {
    char cmd;
    while (scanf(" %c", &cmd) == 1) {
        if (cmd == '1') {
            float a, dx;
            scanf("%f %f", &a, &dx);
            printf("Result: %f\n", cos_derivative(a, dx));
        } else if (cmd == '2') {
            int k;
            scanf("%d", &k);
            printf("Result: %f\n", pi(k));
        } else if (cmd == '0') {
            printf("Switching is not supported in this program (static linking).\n");
        }
    }
    return 0;
}