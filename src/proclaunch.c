#include "proclaunch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>
#endif

/* =========================================================
 * ВСПОМОГАТЕЛЬНАЯ ФУНКЦИЯ ДЛЯ WINDOWS (Сборка командной строки)
 * ========================================================= */
#ifdef _WIN32
static char* build_cmdline(const char *const argv[]) {
    size_t total_len = 0;
    int i;
    // Считаем длину
    for (i = 0; argv[i] != NULL; i++) {
        int has_space = 0;
        const char *p = argv[i];
        while (*p) { if (*p == ' ' || *p == '\t') { has_space = 1; break; } p++; }
        
        if (has_space) {
            total_len += 2 + strlen(argv[i]) + 1; // кавычки и возможные экранирования
        } else {
            total_len += strlen(argv[i]) + 1;
        }
        total_len += 1; // пробел между аргументами
    }
    
    char *cmd = (char*)malloc(total_len + 1);
    if (!cmd) return NULL;
    cmd[0] = '\0';
    
    for (i = 0; argv[i] != NULL; i++) {
        int has_space = 0;
        const char *p = argv[i];
        while (*p) { if (*p == ' ' || *p == '\t') { has_space = 1; break; } p++; }
        
        if (i > 0) strcat(cmd, " ");
        
        if (has_space) {
            strcat(cmd, "\"");
            strcat(cmd, argv[i]); // В простых случаях достаточно просто обрамить кавычками
            strcat(cmd, "\"");
        } else {
            strcat(cmd, argv[i]);
        }
    }
    return cmd;
}
#endif

/* =========================================================
 * ОСНОВНЫЕ ФУНКЦИИ
 * ========================================================= */

int pl_start(const char *const argv[], pl_process *proc) {
#ifdef _WIN32
    char *cmdline = build_cmdline(argv);
    if (!cmdline) return -1;

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessA(NULL, cmdline, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        free(cmdline);
        return -1;
    }

    free(cmdline);
    CloseHandle(pi.hThread);
    proc->handle = (intptr_t)pi.hProcess;
    proc->pid = (long)pi.dwProcessId;
    return 0;
#else
    int pipefd[2];
    if (pipe(pipefd) == -1) return -1;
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
    HANDLE h = (HANDLE)proc->handle;
    if (WaitForSingleObject(h, INFINITE) != WAIT_OBJECT_0) return -1;
    
    DWORD code;
    if (!GetExitCodeProcess(h, &code)) return -1;
    *exit_code = (int)code;
    CloseHandle(h);
    return 0;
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
    HANDLE h = (HANDLE)proc->handle;
    DWORD wait_res = WaitForSingleObject(h, 0);
    
    if (wait_res == WAIT_TIMEOUT) {
        return 0; // Еще работает
    }
    if (wait_res != WAIT_OBJECT_0) {
        return -1; // Ошибка
    }

    DWORD code;
    if (!GetExitCodeProcess(h, &code)) return -1;
    *exit_code = (int)code;
    CloseHandle(h);
    return 1; // Завершился
#else
    int status;
    pid_t res;
    do {
        res = waitpid(proc->pid, &status, WNOHANG);
    } while (res == -1 && errno == EINTR);
    
    if (res == 0) return 0; 
    if (res == -1) return -1; 
    
    if (WIFEXITED(status)) {
        *exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *exit_code = 128 + WTERMSIG(status);
    } else {
        *exit_code = -1;
    }
    return 1; 
#endif
}
