#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

bool validate_double(char* input, double low, double high, double* number, char* err_msg);


void test_validate_double_when_valid(void **state){
    //Arranging
    double number;
    char err_msg[100];

    //Act
    bool result = validate_double("5.5\n", 0.0, 10.0, &number, err_msg);

    //Assert
    assert_true(result);
    assert_double_equal(number, 5.5,0.001);
}


void test_validate_double_when_out_of_range(void **state){
    //Arranging
    double number;
    char err_msg[100];

    //Act
    bool result = validate_double("15.5\n", 0.0, 10.0, &number, err_msg);

    //Assert
    assert_false(result);
    assert_string_equal(err_msg, "Entry must be greater than 0.00 and less than or equal to 10.00. Please try again.");
}







int main(void){
    const struct CMUnitTest tests[]={
        cmocka_unit_test(test_validate_double_when_valid),
        cmocka_unit_test(test_validate_double_when_out_of_range)
    };
    return cmocka_run_group_tests(tests, NULL, NULL);


}