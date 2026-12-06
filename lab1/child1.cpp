#include <unistd.h>

int main() {
    char buf[1024];
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; ++i) {
            if (buf[i] >= 'a' && buf[i] <= 'z') {
                buf[i] = buf[i] - 32;
            }
        }
        write(STDOUT_FILENO, buf, n);
    }
    return 0;
}
