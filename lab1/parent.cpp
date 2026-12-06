#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

void print_error(const char* msg) {
    write(STDERR_FILENO, msg, strlen(msg));
    write(STDERR_FILENO, "\n", 1);
}

int main() {
    int pipe1[2], pipe2[2], pipe3[2];

    if (pipe(pipe1) < 0 || pipe(pipe2) < 0 || pipe(pipe3) < 0) {
        print_error("pipe error");
        return 1;
    }

    pid_t pid1 = fork();
    if (pid1 == 0) {
        dup2(pipe1[0], STDIN_FILENO);
        dup2(pipe2[1], STDOUT_FILENO);
        
        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);
        
        execl("./child1", "child1", NULL);
        exit(1);
    }

    pid_t pid2 = fork();
    if (pid2 == 0) {
        dup2(pipe2[0], STDIN_FILENO);
        dup2(pipe3[1], STDOUT_FILENO);
        
        close(pipe1[0]); close(pipe1[1]);
        close(pipe2[0]); close(pipe2[1]);
        close(pipe3[0]); close(pipe3[1]);
        
        execl("./child2", "child2", NULL);
        exit(1);
    }

    close(pipe1[0]);
    close(pipe2[0]); close(pipe2[1]);
    close(pipe3[1]);

    char buf[1024];
    ssize_t n;

    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        write(pipe1[1], buf, n);
        
        ssize_t m = read(pipe3[0], buf, sizeof(buf));
        if (m > 0) {
            write(STDOUT_FILENO, buf, m);
        }
    }

    close(pipe1[1]);
    close(pipe3[0]);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    return 0;
}
