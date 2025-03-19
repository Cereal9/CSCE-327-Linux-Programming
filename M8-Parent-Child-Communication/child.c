/*-------------------------------------------------------------------------------
 *  FILE:        child.c  
 *  DESCRIPTION: Child process implementation for signal-based IPC.
 *  
 *  DATE:        March 24, 2025  
 *  AUTHOR:      Cesar Real  
 *  COURSE:      CSCE 327 - Linux Programming  
 *  INSTRUCTOR:  Professor Aloia  
 *-------------------------------------------------------------------------------*/


#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <stdatomic.h>

static volatile sig_atomic_t sigtstp_received = 0;
static volatile sig_atomic_t sigusr2_received = 0;
static volatile sig_atomic_t sigterm_received = 0;
static pid_t parent_pid;
static int running_sum = 0;




/**
 * sigtstp_handler - Handles the SIGTSTP signal in the child process.
 * 
 * @signo: Signal number (unused).
 * 
 * This signal handler is triggered when the child process receives SIGTSTP.
 * It performs the following action:
 * - Ignores the `signo` parameter.
 * - Sets the `sigtstp_received` flag to notify the main loop that SIGTSTP has been received.
 * 
 * The child process can check this flag in its main execution loop to take appropriate action 
 * when SIGTSTP is received.
 */
void sigtstp_handler(int signo) {
    (void)signo;
    sigtstp_received = 1;
}





/**
 * sigusr2_handler - Handles the SIGUSR2 signal in the child process.
 * 
 * @signo: Signal number (unused).
 * @info: Pointer to a siginfo_t structure containing signal details.
 * @context: Pointer to a context structure (unused).
 * 
 * This signal handler is triggered when the child process receives SIGUSR2.
 * It performs the following actions:
 * - Ignores the `signo` and `context` parameters.
 * - Checks if the signal was sent by the parent process (`parent_pid`).
 * - If the signal is from the parent, sets the `sigusr2_received` flag to notify
 *   the main loop that SIGUSR2 has been received.
 * 
 * The child process can check this flag in its main execution loop to respond
 * accordingly.
 */
void sigusr2_handler(int signo, siginfo_t *info, void *context) {
    (void)signo;
    (void)context;
    if (info->si_pid == parent_pid) {
        sigusr2_received = 1;
    }
}





/**
 * sigterm_handler - Handles the SIGTERM signal.
 * 
 * @signo: Signal number (unused).
 * 
 * This signal handler is triggered when the process receives SIGTERM.
 * It performs the following action:
 * - Ignores the `signo` parameter.
 * - Sets the `sigterm_received` flag to notify the main loop that SIGTERM has been received.
 * 
 * The process can check this flag in its main execution loop to perform cleanup 
 * and exit gracefully when SIGTERM is received.
 */
void sigterm_handler(int signo) {
    (void)signo;
    sigterm_received = 1;
}






/**
 * setup_signal_handlers - Configures signal handlers for SIGTSTP, SIGUSR2, and SIGTERM.
 * 
 * This function sets up signal handlers for three signals in the child process:
 * 
 * 1. SIGTSTP: Uses `sigtstp_handler` with a basic handler (`sa_handler`).
 * 2. SIGUSR2: Uses `sigusr2_handler` and provides additional signal information 
 *    via `sa_sigaction` (SA_SIGINFO flag is set).
 * 3. SIGTERM: Uses `sigterm_handler` with a simple handler (`sa_handler`).
 * 
 * For each signal:
 * - The signal mask is initialized with `sigemptyset` to ensure no signals are blocked.
 * - The `sigaction` function registers the handler, and if it fails, an error 
 *   message is printed using `perror()`, followed by program termination.
 * 
 * This setup ensures proper handling of signals in the child process, allowing it
 * to respond to external termination, parent signals, and suspend requests.
 */
void setup_signal_handlers() {
    struct sigaction sa_tstp, sa_usr2, sa_term;

    sa_tstp.sa_handler = sigtstp_handler;
    sa_tstp.sa_flags = 0;
    sigemptyset(&sa_tstp.sa_mask);
    if (sigaction(SIGTSTP, &sa_tstp, NULL) == -1) {
        perror("sigaction SIGTSTP");
        exit(EXIT_FAILURE);
    }

    sa_usr2.sa_sigaction = sigusr2_handler;
    sa_usr2.sa_flags = SA_SIGINFO;
    sigemptyset(&sa_usr2.sa_mask);
    if (sigaction(SIGUSR2, &sa_usr2, NULL) == -1) {
        perror("sigaction SIGUSR2");
        exit(EXIT_FAILURE);
    }

    sa_term.sa_handler = sigterm_handler;
    sa_term.sa_flags = 0;
    sigemptyset(&sa_term.sa_mask);
    if (sigaction(SIGTERM, &sa_term, NULL) == -1) {
        perror("sigaction SIGTERM");
        exit(EXIT_FAILURE);
    }
}







int main() {
    parent_pid = getppid();
    setup_signal_handlers();
    printf("Child: Running... Use 'kill -SIGTSTP %d' to interrupt me.\n", getpid());

    while (!sigterm_received) {
        if (sigtstp_received) {
            sigtstp_received = 0;
            running_sum += 10;
            union sigval value;
            value.sival_int = running_sum;
            if (sigqueue(parent_pid, SIGUSR1, value) == -1) {
                perror("sigqueue SIGUSR1");
            } else {
                printf("Child: SIGTSTP received. Sending sum to parent.\n");
            }
        }
        if (sigusr2_received) {
            sigusr2_received = 0;
            printf("Child: Received SIGUSR2 from Parent (%d). Current sum = %d\n", parent_pid, running_sum);
        }
        sleep(1);
    }

    printf("Child: Received SIGTERM, exiting...\n");
    return 0;
}
