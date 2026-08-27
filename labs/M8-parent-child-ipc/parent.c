/*-------------------------------------------------------------------------------
 *  FILE:        parent.c  
 *  DESCRIPTION: Parent process implementation for signal-based IPC.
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
#include <sys/wait.h>
#include <errno.h>
#include <stdatomic.h>



pid_t child_pid;
sigset_t mask;
static volatile sig_atomic_t sigusr1_received = 0;
static volatile sig_atomic_t sigusr2_received = 0;
static volatile sig_atomic_t sigchld_received = 0;
static int received_sum = 0;



void sigusr1_handler(int signo, siginfo_t *info, void *context) {
    (void)signo;
    (void)context;
    if (info->si_pid == child_pid && info->si_code == SI_QUEUE) { //info is a pointer to a structure that has extra information about the signal. (EX. where the signal came from)
        received_sum = info->si_value.sival_int;
        sigusr1_received = 1;
    }
}




void sigusr2_handler(int signo) {
    (void)signo;
    sigusr2_received = 1;
}




void sigchld_handler(int signo) {
    (void)signo;
    while (waitpid(-1, NULL, WNOHANG) > 0);
    sigchld_received = 1;
}





void setup_signal_handlers() {
    struct sigaction sa_usr1, sa_usr2, sa_chld;

    sa_usr1.sa_sigaction = sigusr1_handler; //tells the OS to call sigusr1_handler when SIGUSR1 arrives. similary to the rest of the handlers
    sa_usr1.sa_flags = SA_SIGINFO;
    sigemptyset(&sa_usr1.sa_mask);
    
    //Checking status of SIGUSR1
    if (sigaction(SIGUSR1, &sa_usr1, NULL) == -1) {
        perror("sigaction SIGUSR1");
        exit(EXIT_FAILURE);
    }

    sa_usr2.sa_handler = sigusr2_handler;
    sa_usr2.sa_flags = 0;
    sigemptyset(&sa_usr2.sa_mask);

    //Checking status of SIGUSR2
    if (sigaction(SIGUSR2, &sa_usr2, NULL) == -1) {
        perror("sigaction SIGUSR2");
        exit(EXIT_FAILURE);
    }

    sa_chld.sa_handler = sigchld_handler;
    sa_chld.sa_flags = SA_NOCLDSTOP;
    sigemptyset(&sa_chld.sa_mask);
    
    //Checking status of SIGCHLD
    if (sigaction(SIGCHLD, &sa_chld, NULL) == -1) {
        perror("sigaction SIGCHLD");
        exit(EXIT_FAILURE);
    }
}






int main() {
    setup_signal_handlers();
    
    child_pid = fork();
    //Checking if child process is sucessful
    if (child_pid == -1) {
        perror("fork failed");
        exit(EXIT_FAILURE);
    }

    //Two process are executing at the same time however, one process recieves the child PID and
    //the child process receives a 0. So in the child process it will exect the second part of this if statement
    if (child_pid > 0) { // Parent Process
        printf("Parent: fork-exec sucessful. Child pid (%d)\n", child_pid);
        while (!sigchld_received) {

            printf("Parent: Working...\n");
            sigsuspend(&mask);
            //waiting for signal from bash script
            if (sigusr1_received) {
                printf("Parent: Received SIGUSR1 from child. Sum: %d\n", received_sum);
                sigusr1_received = 0;
                if (kill(child_pid, SIGUSR2) == -1) {
                    perror("kill SIGUSR2");
                }
            }
            //need to check this if statement
            if (sigusr2_received) {
                printf("Parent: Child acknowledged receipt.\n");
                sigusr2_received = 0;
            }
            sleep(1);
        }

        int status;
        waitpid(child_pid, &status, 0);
        printf("Parent: Child (PID: %d)has terminated with exit status 0. Exiting.\n", child_pid);
    } 
    else { // Child Process
        execl("./child", "child", NULL);
        perror("execl failed");
        exit(EXIT_FAILURE);
    }
    return 0;
}