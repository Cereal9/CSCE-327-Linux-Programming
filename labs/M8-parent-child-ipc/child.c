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





void sigtstp_handler(int signo) {
    (void)signo;
    sigtstp_received = 1;
}






void sigusr2_handler(int signo, siginfo_t *info, void *context) {
    (void)signo;
    (void)context;
    if (info->si_pid == parent_pid) {
        sigusr2_received = 1;
    }
}






void sigterm_handler(int signo) {
    (void)signo;
    sigterm_received = 1;
}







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
    int running_sum = 0;
    parent_pid = getppid();
    setup_signal_handlers();
    printf("Child: Running... Use 'kill -SIGTSTP %d' to interrupt me.\n", getpid());

    while (!sigterm_received) {
        running_sum += 10;
        //looping until singal has been sent by the bash script 
        if (sigtstp_received) {
            sigtstp_received = 0;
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