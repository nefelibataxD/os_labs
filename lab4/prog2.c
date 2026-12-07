#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>

typedef float (*cos_deriv_t)(float, float);
typedef float (*pi_t)(int);

int main() {
    void *lib1 = dlopen("./libmath1.so", RTLD_LAZY);
    void *lib2 = dlopen("./libmath2.so", RTLD_LAZY);

    if (!lib1 || !lib2) {
        fprintf(stderr, "Error: Cannot load libraries. Check paths.\n");
        return 1;
    }

    cos_deriv_t cos_deriv = (cos_deriv_t)dlsym(lib1, "cos_derivative");
    pi_t pi_func = (pi_t)dlsym(lib1, "pi");
    int current_impl = 1;

    if (!cos_deriv || !pi_func) {
        fprintf(stderr, "Error: Cannot find symbols in lib1.\n");
        return 1;
    }

    char cmd;
    while (scanf(" %c", &cmd) == 1) {
        if (cmd == '0') {
            if (current_impl == 1) {
                cos_deriv = (cos_deriv_t)dlsym(lib2, "cos_derivative");
                pi_func = (pi_t)dlsym(lib2, "pi");
                current_impl = 2;
                printf("Switched to implementation 2\n");
            } else {
                cos_deriv = (cos_deriv_t)dlsym(lib1, "cos_derivative");
                pi_func = (pi_t)dlsym(lib1, "pi");
                current_impl = 1;
                printf("Switched to implementation 1\n");
            }
        } else if (cmd == '1') {
            float a, dx;
            scanf("%f %f", &a, &dx);
            printf("Result: %f\n", cos_deriv(a, dx));
        } else if (cmd == '2') {
            int k;
            scanf("%d", &k);
            printf("Result: %f\n", pi_func(k));
        }
    }

    dlclose(lib1);
    dlclose(lib2);
    return 0;
}