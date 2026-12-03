#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h> /* Добавили для fcntl */
#endif

int pl_start(const char *const argv[], pl_process *proc) {
#ifdef _WIN32
    return -1;
#else
    int pipefd[2];
    if (pipe(pipefd) == -1) return -1;
    
    /* ВОТ ОНО! Устанавливаем флаг FD_CLOEXEC для записи */
    fcntl(pipefd[1], F_SETFD, FD_CLOEXEC);

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }

    if (pid == 0) {
        close(pipefd[0]);
        execvp(argv[0], (char *const *)argv);
        int err = errno;
        write(pipefd[1], &err, sizeof(err));
        _exit(127);
    }

    close(pipefd[1]);
    int err = 0;
    ssize_t n = read(pipefd[0], &err, sizeof(err));
    close(pipefd[0]);

    if (n > 0) {
        waitpid(pid, NULL, 0);
        return -1;
    }

    proc->pid = pid;
    proc->handle = 0;
    return 0;
#endif
}

int pl_wait(pl_process *proc, int *exit_code) {
#ifdef _WIN32
    return -1;
#else
    int status;
    pid_t res;
    do {
        res = waitpid(proc->pid, &status, 0);
    } while (res == -1 && errno == EINTR);

    if (res == -1) return -1;

    if (WIFEXITED(status)) {
        *exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *exit_code = 128 + WTERMSIG(status);
    } else {
        *exit_code = -1;
    }
    return 0;
#endif
}

int pl_poll(pl_process *proc, int *exit_code) {
#ifdef _WIN32
    return -1;
#else
    int status;
    pid_t res;
    
    do {
        res = waitpid(proc->pid, &status, WNOHANG);
    } while (res == -1 && errno == EINTR);
    
    if (res == 0) return 0; /* Еще работает */
    if (res == -1) return -1; /* Ошибка */
    
    if (WIFEXITED(status)) {
        *exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *exit_code = 128 + WTERMSIG(status);
    } else {
        *exit_code = -1;
    }
    return 1; /* Завершился */
#endif
}
