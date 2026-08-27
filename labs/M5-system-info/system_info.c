#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define BUFFER_SIZE 256  // Defines the buffer size for reading lines from files. 
                         // It only reads 256 bits from a given file and
                         // Also limits the amount of bits/data read from a file


void get_hostname() {
    FILE *file = fopen("/proc/sys/kernel/hostname", "r");
    if (!file) {
        perror("Error opening /proc/sys/kernel/hostname");
        return;
    }
    char hostname[BUFFER_SIZE];
    if (fgets(hostname, sizeof(hostname), file)) {
        printf("Current Host Name:           %s", hostname);
    }
    fclose(file);
}



void get_cpu_info() {
    FILE *file = fopen("/proc/cpuinfo", "r");
    if (!file) {
        perror("Error opening /proc/cpuinfo");
        return;
    }
    char buffer[BUFFER_SIZE];
    char model_name[BUFFER_SIZE] = "";
    char cpu_type[BUFFER_SIZE] = "";
    int cores = 0;
    
    while (fgets(buffer, sizeof(buffer), file)) {
        if (strncmp(buffer, "vendor_id", 9) == 0)
            sscanf(buffer, "vendor_id : %s", cpu_type);
        else if (strncmp(buffer, "model", 5) == 0 && strstr(buffer, "name"))
            sscanf(buffer, "model name : %[^\n]", model_name);
        else if (strncmp(buffer, "cpu cores", 9) == 0)
            sscanf(buffer, "cpu cores : %d", &cores);
    }
    fclose(file);
    printf("CPU Type:                    %s\n", cpu_type);
    printf("CPU Model:                   %s\n", model_name);
    printf("CPU Cores:                   %d\n", cores);
}



void get_kernel_version() {
    FILE *file = fopen("/proc/version", "r");
    if (!file) {
        perror("Error opening /proc/version");
        return;
    }
    char buffer[BUFFER_SIZE];
    if (fgets(buffer, sizeof(buffer), file)) {
        char *start = strstr(buffer, "Linux version ");
        if (start) {
            char version[BUFFER_SIZE];
            sscanf(start, "Linux version %s", version);
            printf("Kernel Version:              Linux version %s\n", version);
        }
    }
    fclose(file);
}






void get_memory_info() {
    FILE *file = fopen("/proc/meminfo", "r");
    if (!file) {
        perror("Error opening /proc/meminfo");
        return;
    }
    char buffer[BUFFER_SIZE];
    int mem_total = 0, mem_available = 0;
    while (fgets(buffer, sizeof(buffer), file)) {
        if (strncmp(buffer, "MemTotal", 8) == 0)
            sscanf(buffer, "MemTotal: %d kB", &mem_total);
        else if (strncmp(buffer, "MemAvailable", 11) == 0)
            sscanf(buffer, "MemAvailable: %d kB", &mem_available);
    }
    fclose(file);
    printf("Memory Configured:           %d kB\n", mem_total);
    printf("Memory Available:            %d kB\n", mem_available);
}




void get_uptime() {
    FILE *file = fopen("/proc/uptime", "r");
    if (!file) {
        perror("Error opening /proc/uptime");
        return;
    }
    double uptime;
    fscanf(file, "%lf", &uptime);
    fclose(file);
    
    int days = uptime / 86400;
    int hours = ((int)uptime % 86400) / 3600;
    int minutes = ((int)uptime % 3600) / 60;
    int seconds = (int)uptime % 60;
    
    printf("Uptime:                      %d:%02d:%02d:%02d\n", days, hours, minutes, seconds);
}





void get_cpu_time() {
    FILE *file = fopen("/proc/stat", "r");
    if (!file) {
        perror("Error opening /proc/stat");
        return;
    }
    char buffer[BUFFER_SIZE];
    long user, nice, system, idle;
    while (fgets(buffer, sizeof(buffer), file)) {
        if (strncmp(buffer, "cpu ", 4) == 0) {
            sscanf(buffer, "cpu %ld %ld %ld %ld", &user, &nice, &system, &idle);
            printf("Time Spent in User Mode:     %ld ms\n", user * 10);
            printf("Time Spent in System Mode:   %ld ms\n", system * 10);
            printf("Time Spent in Idle Mode:     %ld ms\n", idle * 10);
            break;
        }
    }
    fclose(file);
}





int main() {
    printf("----------------------------------------------------------------------------\n");
    printf("                             System Information\n");
    printf("----------------------------------------------------------------------------\n");
    get_hostname();
    get_cpu_info();
    get_kernel_version();
    get_memory_info();
    get_uptime();
    get_cpu_time();
    printf("----------------------------------------------------------------------------\n");
    return 0;
}
