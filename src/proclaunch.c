#include "proclaunch.h"
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>

int pl_start(const char *const argv[], pl_process *proc) {
    size_t len = 0;
    for (int i = 0; argv[i] != NULL; i++) {
        len += strlen(argv[i]) + 3; 
    }
    char *cmd = (char*)malloc(len + 1);
    if (!cmd) return -1;
    cmd[0] = '\0';
    for (int i = 0; argv[i] != NULL; i++) {
        strcat(cmd, "\"");
        strcat(cmd, argv[i]);
        strcat(cmd, "\" ");
    }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        free(cmd);
        return -1;
    }

    free(cmd);
    CloseHandle(pi.hThread);
    proc->handle = (intptr_t)pi.hProcess;
    proc->pid = (long)pi.dwProcessId;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code) {
    WaitForSingleObject((HANDLE)proc->handle, INFINITE);
    DWORD code;
    GetExitCodeProcess((HANDLE)proc->handle, &code);
    CloseHandle((HANDLE)proc->handle);
    *exit_code = (int)code;
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code) {
    DWORD res = WaitForSingleObject((HANDLE)proc->handle, 0);
    if (res == WAIT_TIMEOUT) return 0;
    if (res == WAIT_OBJECT_0) {
        DWORD code;
        GetExitCodeProcess((HANDLE)proc->handle, &code);
        CloseHandle((HANDLE)proc->handle);
        *exit_code = (int)code;
        return 1;
    }
    return -1;
}

#else
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>

int pl_start(const char *const argv[], pl_process *proc) {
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
    close(pipefd[0]);

    if (n > 0) {
        waitpid(pid, NULL, 0);
        return -1;
    }

    proc->pid = pid;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code) {
    int status;
    pid_t res;
    do {
        res = waitpid(proc->pid, &status, 0);

    if (res == -1) return -1;
    
    if (WIFEXITED(status)) {
        *exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        *exit_code = 128 + WTERMSIG(status);
    } else {
        *exit_code = -1;
    }
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code) {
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
}
#endif    
    

