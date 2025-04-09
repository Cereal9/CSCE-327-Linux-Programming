/**
 * This is the public facing header file
 */
#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include "queue_internal.h"
#include "common.h"


typedef struct queue queue_t;

/// @brief Create a queue with the given
/// mutex and condition variables.
/// @param mutex used to synchronize access to critcal sections
/// @param cond_var
/// @return queue
queue_t *queue_init(pthread_mutex_t *mutex, pthread_cond_t *cond_var){
    // Allocate memory for the queue
    queue_t *que = (queue_t *) malloc(sizeof(queue_t));

    if (!que){
        perror("queue_init:malloc");
        exit(EXIT_FAILURE);
    }

    
    que->size = 0;
    que->mutex = mutex;
    que->cond_var = cond_var;
    que->isclosed = false;

    que->header = calloc(1,sizeof(queue_node_t));

    if(!que->header){
        perror("queue_init:header");
        exit(EXIT_FAILURE);
    }

    que->tail = que->header;

    return que;
}

/// @brief Add the data to the back of the queue.
/// @param que the queue
/// @param data the data
void queue_enqueue(queue_t* que, void* data){
    if(!que){
        handle_error("Invalid queue structure");
    }

    if(!data){
        handle_error("Invalid data input passed");
    }

    queue_node_t* node = malloc(sizeof(queue_node_t));

    node->data = data;
    node->next = NULL;
    //BEGIN CS
    LOCK_MTX(que->mutex);
    que->tail->next = node;
    que->tail = node;
    que->size +=1;
    //END CS
    UNLOCK_MTX(que->mutex);
 }

 /// @brief Remove the header data from the queue
 /// @param que 
 void queue_dequeue(queue_t* que){
    if(!que){
        handle_error("queue_dequeue:malloc");
    }
    //not sure if this is the correct way to use the void* data type
    void* value = que->header->data;
    queue_node_t* OldNode = que->header;
    if(que->size == 1){
        que->header = NULL;
        que->tail = NULL;
    }
    else{
        que->header = que->header->next;
    }
    free(OldNode);
    que->size -=1;
 }




 /// @brief 
 /// @param que 
 void queue_close(queue_t* que){
    LOCK_MTX(que->mutex);
    que->isclosed = true;
    UNLOCK_MTX(que->mutex);
 }




/// @brief 
/// @param que 
/// @return 
int queue_size(queue_t* que){
    return que->size;
}




/// @brief 
/// @param que 
/// @return 
bool queue_isclose(queue_t* que){
    bool closed = true;
    LOCK_MTX(que->mutex);
    closed = que->isclosed;
    UNLOCK_MTX(que->mutex);
    return que->isclosed;
}



/// @brief  
/// @param que 
void queue_destroy(queue_t* que){
    LOCK_MTX(que->mutex);
    free(que->header);
    free(que);
    UNLOCK_MTX(que->mutex);
 }