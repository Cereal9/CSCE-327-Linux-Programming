/**
 * This is the public facing header file
 */
#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include "queue_internal.h"
#include "common.h"

#define LOCK_MTX(mtx) pthread_mutex_lock(mtx)
#define UNLOCK_MTX(mtx) pthread_mutex_unlock(mtx)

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
        handle_error("queue_init: malloc");
    }

    que->header = NULL;
    que->tail = NULL;
    que->size = 0;
    que->mutex = mutex;
    que->cond_var = cond_var;

    return que;
}

// /// @brief Add the data to the back of the queue.
// /// @param que the queue
// /// @param data the data
// void queue_enqueue(queue_t* que, void* data){
//     queue_node_t* node = malloc(sizeof(queue_node_t));
//     if(!que){
//         handle_error("queue_enqueue:malloc");
//     }
//     //special case when theres only one element being added to the queue. need code for it
//     node->data = data;
//     node->next = NULL;
//     //BEGIN CS
//     LOCK_MTX(que->mutex);
//     que->tail->next = node;
//     que->tail = node;
//     que->size +=1;
//     //END CS
//     UNLOCK_MTX(que->mutex);
//  }

//  /// @brief Remove the header data from the queue
//  /// @param que 
//  void queue_dequeue(queue_t* que){
//     queue_node_t* node = malloc(sizeof(queue_node_t));
//     if(!que){
//         handle_error("queue_dequeue:malloc");
//     }
//     //not sure if this is the correct way to use the void* data type
//     void* value = que->header->data;

//     queue_node_t* OldNode = que->header;
//     if(que->size == 1){
//         que->header = NULL;
//         que->tail = NULL;
//     }
//     else{
//         que->header = que->header->next;

//     }

//     free(OldNode);
//     que->size -=1;
//  }




// //  void queue_close(queue_t* que){
// //     queue_node_t* node = malloc(sizeof(queue_node_t));
// //     if(!que){
// //         handle_error("queue_enqueue:malloc");
// //     }
// //     //needs code
// //  }




// /// @brief 
// /// @param que 
// /// @return 
// int queue_size(queue_t* que){
//     queue_node_t* node = malloc(sizeof(queue_node_t));

//     if(!que){
//         handle_error("queue_enqueue:malloc");
//     }
    
//     return que->size;
// }




// /// @brief Checking if the queue is empty
// /// @param que 
// /// @return 
// bool queue_isclose(queue_t* que){
//     queue_node_t* node = malloc(sizeof(queue_node_t));

//     if(!que){
//         handle_error("queue_enqueue:malloc");
//     }
    
//     return (que->size == 0);
// }



// /// @brief  Iterates over the entire queue so it deletes every node and the queue itself
// /// @param que 
// void queue_destroy(queue_t* que){
//     queue_node_t* currentNode = que->header;
//     LOCK_MTX(que->mutex);
//     while(currentNode != NULL){
//         queue_node_t* tempNode = currentNode;
//         currentNode = currentNode->next;
//         free(tempNode);
//     }
//     free(que);
//     UNLOCK_MTX(que->mutex);
//  }