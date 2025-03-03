#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

#define PRINT_IDS(stage) \
    do { \
        uid_t r, e, s; \
        if (getresuid(&r, &e, &s) == -1) { \
            perror("getresuid"); \
            exit(EXIT_FAILURE); \
        } \
        printf(stage ": RUID=%d, EUID=%d, SUID=%d\n", r, e, s); \
    } while (0)

int main() {
    PRINT_IDS("t0: Running with root privileges");

    // Drop privileges temporarily
    if (seteuid(getuid()) == -1) {
        perror("seteuid");
        exit(EXIT_FAILURE);
    }
    PRINT_IDS("t1: Dropped privileges temporarily");

    // Restore privileges
    if (seteuid(0) == -1) {
        perror("seteuid");
        exit(EXIT_FAILURE);
    }
    PRINT_IDS("t2: Restored privileges");

    // Drop privileges again
    if (seteuid(getuid()) == -1) {
        perror("seteuid");
        exit(EXIT_FAILURE);
    }
    PRINT_IDS("t3: Dropped privileges again");

    // Permanently drop privileges
    printf("t4: Permanently dropping privileges...\n");
    if (setresuid(getuid(), getuid(), getuid()) == -1) {
        perror("setresuid");
        exit(EXIT_FAILURE);
    }
    PRINT_IDS("t4: After permanent drop");

    // Attempt to restore privileges
    printf("t5: Attempting to restore privileges...\n");
    if (seteuid(0) == -1) {
        perror("t5: Failed to restore privileges");
    } else {
        PRINT_IDS("t5: Restored privileges");
    }

    return EXIT_SUCCESS;
}
