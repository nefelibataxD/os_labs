#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#define SHM_SIZE 4096
#define SHM1_NAME "/shm_stage1"
#define SHM2_NAME "/shm_stage2"
#define SHM3_NAME "/shm_stage3"
#define SEM1_NAME "/sem_stage1"
#define SEM2_NAME "/sem_stage2"
#define SEM3_NAME "/sem_stage3"

typedef struct {
    uint32_t length;
    char text[SHM_SIZE];
} SharedBuffer;

void print_error(const char* msg) {
    (void)write(STDERR_FILENO, msg, strlen(msg));
    (void)write(STDERR_FILENO, "\n", 1);
}

int main() {
    int shm1_fd = shm_open(SHM1_NAME, O_CREAT | O_RDWR, 0666);
    int shm2_fd = shm_open(SHM2_NAME, O_CREAT | O_RDWR, 0666);
    int shm3_fd = shm_open(SHM3_NAME, O_CREAT | O_RDWR, 0666);

    if (shm1_fd < 0 || shm2_fd < 0 || shm3_fd < 0) {
        print_error("shm_open error");
        return 1;
    }

    (void)ftruncate(shm1_fd, sizeof(SharedBuffer));
    (void)ftruncate(shm2_fd, sizeof(SharedBuffer));
    (void)ftruncate(shm3_fd, sizeof(SharedBuffer));

    SharedBuffer* shm1 = (SharedBuffer*)mmap(NULL, sizeof(SharedBuffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm1_fd, 0);
    SharedBuffer* shm2 = (SharedBuffer*)mmap(NULL, sizeof(SharedBuffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm2_fd, 0);
    SharedBuffer* shm3 = (SharedBuffer*)mmap(NULL, sizeof(SharedBuffer), PROT_READ | PROT_WRITE, MAP_SHARED, shm3_fd, 0);

    sem_t* sem1 = sem_open(SEM1_NAME, O_CREAT, 0666, 0);
    sem_t* sem2 = sem_open(SEM2_NAME, O_CREAT, 0666, 0);
    sem_t* sem3 = sem_open(SEM3_NAME, O_CREAT, 0666, 0);

    pid_t pid1 = fork();
    if (pid1 == 0) {
        while (1) {
            sem_wait(sem1);
            if (shm1->length == UINT32_MAX) {
                shm2->length = UINT32_MAX;
                sem_post(sem2);
                break;
            }
            for (uint32_t i = 0; i < shm1->length; ++i) {
                if (shm1->text[i] >= 'a' && shm1->text[i] <= 'z') {
                    shm1->text[i] -= 32;
                }
            }
            memcpy(shm2->text, shm1->text, shm1->length);
            shm2->length = shm1->length;
            sem_post(sem2);
        }
        munmap(shm1, sizeof(SharedBuffer)); munmap(shm2, sizeof(SharedBuffer)); munmap(shm3, sizeof(SharedBuffer));
        exit(0);
    }

    pid_t pid2 = fork();
    if (pid2 == 0) {
        while (1) {
            sem_wait(sem2);
            if (shm2->length == UINT32_MAX) {
                shm3->length = UINT32_MAX;
                sem_post(sem3);
                break;
            }
            for (uint32_t i = 0; i < shm2->length; ++i) {
                if (shm2->text[i] == ' ' || shm2->text[i] == '\t' || shm2->text[i] == '\n') {
                    shm2->text[i] = '_';
                }
            }
            memcpy(shm3->text, shm2->text, shm2->length);
            shm3->length = shm2->length;
            sem_post(sem3);
        }
        munmap(shm1, sizeof(SharedBuffer)); munmap(shm2, sizeof(SharedBuffer)); munmap(shm3, sizeof(SharedBuffer));
        exit(0);
    }

    char buf[1024];
    ssize_t n;

    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        if (n > 0 && buf[n - 1] == '\n') {
            n--;
        }
        
        memcpy(shm1->text, buf, n);
        shm1->length = n;
        sem_post(sem1);

        sem_wait(sem3);
        if (shm3->length == UINT32_MAX) break;
        (void)write(STDOUT_FILENO, shm3->text, shm3->length);
    }

    shm1->length = UINT32_MAX;
    sem_post(sem1);

    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    munmap(shm1, sizeof(SharedBuffer)); munmap(shm2, sizeof(SharedBuffer)); munmap(shm3, sizeof(SharedBuffer));
    close(shm1_fd); close(shm2_fd); close(shm3_fd);
    
    sem_close(sem1); sem_close(sem2); sem_close(sem3);
    shm_unlink(SHM1_NAME); shm_unlink(SHM2_NAME); shm_unlink(SHM3_NAME);
    sem_unlink(SEM1_NAME); sem_unlink(SEM2_NAME); sem_unlink(SEM3_NAME);

    return 0;
}