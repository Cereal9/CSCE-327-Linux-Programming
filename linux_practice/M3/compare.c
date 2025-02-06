#include <stdio.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>


void *alloc_bytes(size_t num_bytes){
    char *ptr = NULL;
    ptr = malloc(num_bytes);
    if (!ptr){
        perror("alloc_bytes");
        fprintf(stderr, "alloc_bytes(%ld) failed \n", num_bytes);
        exit(EXIT_FAILURE);
    }

    memset(ptr, 'a',num_bytes);
    ptr[num_bytes-1] = '\0';
    return ptr;

}

int main(void){
    printf("malloc_stats test driver \n");
    malloc_stats();

    char *ptr = alloc_bytes(1024);

    printf("\nAllocated 1024 bytes (%p)\n", ptr);
    malloc_stats();
    free(ptr);
    ptr = NULL;
    
    printf("\nMalloc stats after call to free... %p\n", ptr);
    malloc_stats();

    
}