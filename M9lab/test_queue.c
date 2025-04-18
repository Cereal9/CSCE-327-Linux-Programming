#include <malloc.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

// cmocka.h must be included after all other includes
#include <cmocka.h>

#include "queue_internal.h"

#define UNUSED(x) (void)(x)

typedef struct {
    int x;
} data_t;

int __wrap_pthread_mutex_lock(pthread_mutex_t* mtx){
    UNUSED(mtx);
    return mock_type(int);
}

int __wrap_pthread_mutex_unlock(pthread_mutex_t* mtx){
    UNUSED(mtx);
    return mock_type(int);
}

void test_queue_init(void** state) {
    UNUSED(state);
    // Arrange
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;

    // Act
    queue_t* que = queue_init(&mutex, &cond_var);

    // Assert
    assert_non_null(que);
    assert_ptr_equal(que->mutex, &mutex);
    assert_ptr_equal(que->cond_var, &cond_var);
    assert_false(que->isclosed);
    assert_int_equal(que->size, 0);
    assert_non_null(que->header);
    assert_ptr_equal(que->header, que->tail);

    // cleanup
    free(que->header);
    free(que);
}

void test_queue_enqueue_when_q_empty(void** state) {
    UNUSED(state);
    // Arrange
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;
    data_t data;
    will_return(__wrap_pthread_mutex_lock, 0);
    will_return(__wrap_pthread_mutex_unlock, 0);

    // Act
    queue_t* que = queue_init(&mutex, &cond_var);
    queue_enqueue(que, &data);

    // Assert
    assert_int_equal(que->size, 1);
    assert_ptr_equal(que->header->next, que ->tail);
    assert_null(que->header->data);
    assert_non_null(que->tail);
    assert_non_null(que->tail->data);

    free(que->tail);
    free(que->header);
    free(que);
}

void test_queue_dequeue_removes_element(void** state){
    UNUSED(state);
    // Arrange
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;
    data_t data1,data2,data3;
    will_return_always(__wrap_pthread_mutex_lock, 0);
    will_return_always(__wrap_pthread_mutex_unlock, 0);
    //Act
    queue_t* que = queue_init(&mutex, &cond_var);
    queue_enqueue(que, &data1);
    queue_enqueue(que, &data2);
    queue_enqueue(que, &data3);
    // Assert
    assert_int_equal(que->size, 3);
    //Assert

    free(que->tail);
    free(que->header);
    free(que);
}

void test_queue_dequeue_returns_correct_data(void** state) {
    UNUSED(state);
    // Arrange
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;
    data_t data1 = { .x = 1 };
    data_t data2 = { .x = 2 };
    data_t data3 = { .x = 3 };
    will_return_always(__wrap_pthread_mutex_lock, 0);
    will_return_always(__wrap_pthread_mutex_unlock, 0);

    // Act
    queue_t* que = queue_init(&mutex, &cond_var);
    queue_enqueue(que, &data1);
    queue_enqueue(que, &data2);
    queue_enqueue(que, &data3);

    // Assert
    assert_int_equal(que->size, 3);

    // Dequeue the first element
    data_t* dequeued_data = (data_t*)queue_dequeue(que);

    // Verify that the dequeued data is data1
    assert_non_null(dequeued_data);
    assert_ptr_equal(dequeued_data, &data1);
    assert_int_equal(dequeued_data->x, 1);

    // Cleanup
    free(que->tail);
    free(que->header);
    free(que);
}

void test_queue_destroy(void **state) {
    UNUSED(state);

    // Arrange
    pthread_mutex_t mutex;
    pthread_cond_t cond_var;
    queue_t* que = queue_init(&mutex, &cond_var);
    will_return_always(__wrap_pthread_mutex_lock, 0);
    will_return_always(__wrap_pthread_mutex_unlock, 0);
    // Enqueue some data
    data_t data1,data2,data3;
    queue_enqueue(que, &data1);
    queue_enqueue(que, &data2);
    queue_enqueue(que, &data3);

    // Assert before destruction

    // Act
    queue_destroy(que);

    // Assert after destruction
    // No explicit assertions here since the queue is destroyed.
    // Use Valgrind to ensure no memory leaks.
}

int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_queue_init),
        cmocka_unit_test(test_queue_enqueue_when_q_empty),
        cmocka_unit_test(test_queue_dequeue_removes_element),
        cmocka_unit_test(test_queue_dequeue_returns_correct_data),
        cmocka_unit_test(test_queue_destroy)
    };
    return cmocka_run_group_tests(tests, NULL, NULL);
}