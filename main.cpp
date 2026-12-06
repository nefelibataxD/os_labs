#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <string>

void print_error(const char* msg) {
    write(STDERR_FILENO, msg, strlen(msg));
    write(STDERR_FILENO, ": ", 2);
    write(STDERR_FILENO, strerror(errno), strlen(strerror(errno)));
    write(STDERR_FILENO, "\n", 1);
}

bool is_prime(int n) {
    if (n <= 1) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;
    for (int i = 3; i * i <= n; i += 2) {
        if (n % i == 0) return false;
    }
    return true;
}

int parse_number(const std::string& str) {
    if (str.empty()) return 0;
    int res = 0;
    int sign = 1;
    size_t i = 0;

    if (str[i] == '-') {
        sign = -1;
        i++;
    }
    else if (str[i] == '+') {
        i++;
    }

    for (; i < str.length(); ++i) {
        if (str[i] >= '0' && str[i] <= '9') {
            res = res * 10 + (str[i] - '0');
        }
        else {
            break;
        }
    }
    return res * sign;
}

void child_process(int file_fd, int pipe_write_fd) {
    char buf[1024];
    std::string num_str;
    ssize_t bytes_read;

    while ((bytes_read = read(file_fd, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < bytes_read; ++i) {
            char c = buf[i];
            if (c == '\n') {
                if (!num_str.empty()) {
                    int num = parse_number(num_str);

                    if (num < 0 || is_prime(num)) {
                        close(file_fd);
                        close(pipe_write_fd);
                        exit(0);
                    }
                    else {
                        num_str += '\n';
                        write(pipe_write_fd, num_str.c_str(), num_str.length());
                    }
                    num_str.clear();
                }
            }
            else if (c != '\r') {
                num_str += c;
            }
        }
    }

    if (bytes_read < 0) {
        print_error("read file error");
        exit(1);
    }

    if (!num_str.empty()) {
        int num = parse_number(num_str);
        if (num < 0 || is_prime(num)) {
            exit(0);
        }
        else {
            num_str += '\n';
            write(pipe_write_fd, num_str.c_str(), num_str.length());
        }
    }

    close(file_fd);
    close(pipe_write_fd);
    exit(0);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        write(STDERR_FILENO, "Usage: ./lab <filename>\n", 24);
        return 1;
    }

    int file_fd = open(argv[1], O_RDONLY);
    if (file_fd < 0) {
        print_error("open file error");
        return 1;
    }

    int pipefd[2];
    if (pipe(pipefd) < 0) {
        print_error("pipe error");
        close(file_fd);
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        print_error("fork error");
        close(file_fd);
        close(pipefd[0]);
        close(pipefd[1]);
        return 1;
    }

    if (pid == 0) {
        close(pipefd[0]);
        child_process(file_fd, pipefd[1]);
    }
    else {
        close(pipefd[1]);
        close(file_fd);

        char buf[1024];
        ssize_t bytes_read;

        while ((bytes_read = read(pipefd[0], buf, sizeof(buf))) > 0) {
            ssize_t written = 0;
            while (written < bytes_read) {
                ssize_t w = write(STDOUT_FILENO, buf + written, bytes_read - written);
                if (w < 0) {
                    print_error("write stdout error");
                    break;
                }
                written += w;
            }
        }

        if (bytes_read < 0) {
            print_error("read pipe error");
        }

        close(pipefd[0]);

        int status;
        if (waitpid(pid, &status, 0) < 0) {
            print_error("waitpid error");
        }
    }

    return 0;
}