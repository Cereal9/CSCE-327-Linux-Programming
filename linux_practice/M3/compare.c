#include <stdio.h>
#include <malloc.h>
#include "malloc.h"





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