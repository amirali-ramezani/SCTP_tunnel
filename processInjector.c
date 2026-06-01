#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <pid>\n", argv[0]);
        return 1;
    }

    pid_t target = atoi(argv[1]);
    
    // Attach to target process
    if (ptrace(PTRACE_ATTACH, target, NULL, NULL) < 0) {
        perror("PTRACE_ATTACH failed");
        return 1;
    }

    // Wait for the process to stop
    int status;
    waitpid(target, &status, 0);

    printf("Attached to PID %d. Process is stopped.\n", target);

    // Example: Read 8 bytes from the current stack pointer (RSP)
    struct user_regs_struct regs;
    if (ptrace(PTRACE_GETREGS, target, NULL, &regs) == 0) {
        long word = ptrace(PTRACE_PEEKDATA, target, (void *)regs.rsp, NULL);
        if (errno == 0) {
            printf("Read from RSP (0x%lx): 0x%016lx\n", regs.rsp, word);
        } else {
            perror("PTRACE_PEEKDATA");
        }
    } else {
        perror("PTRACE_GETREGS");
    }

    // Detach and resume execution
    ptrace(PTRACE_DETACH, target, NULL, NULL);
    printf("Detached. Process resumed.\n");
    return 0;
}