#include "proclaunch.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#endif

int pl_start(const char *const argv[], pl_process *proc) {
    /* Здесь будет код запуска */
    return -1; 
}

int pl_wait(pl_process *proc, int *exit_code) {
    /* Здесь будет код ожидания */
    return -1;
}

int pl_poll(pl_process *proc, int *exit_code) {
    /* Здесь будет код проверки без ожидания */
    return -1;
}
