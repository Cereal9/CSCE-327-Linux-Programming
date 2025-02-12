#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

bool validate_double(char* input, double low, double high, double* number, char* err_msg);

/** 
 * Test valid input within range.
 */
void test_validate_double_when_valid(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("5.5\n", 0.0, 10.0, &number, err_msg);

    assert_true(result);
    assert_double_equal(number, 5.5, 0.001);
}

/** 
 * Test input below the lower boundary.
 */
void test_validate_double_when_below_range(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("-1.0\n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be greater than 0.00 and less than or equal to 10.00. Please try again.");
}

/** 
 * Test input at the lower boundary (valid).
 */
void test_validate_double_when_at_lower_bound(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("0.0\n", 0.0, 10.0, &number, err_msg);

    assert_true(result);
    assert_double_equal(number, 0.0, 0.001);
}

/** 
 * Test input at the upper boundary (valid).
 */
void test_validate_double_when_at_upper_bound(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("10.0\n", 0.0, 10.0, &number, err_msg);

    assert_true(result);
    assert_double_equal(number, 10.0, 0.001);
}

/** 
 * Test input above the upper boundary.
 */
void test_validate_double_when_above_range(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("11.0\n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be greater than 0.00 and less than or equal to 10.00. Please try again.");
}

/** 
 * Test non-numeric input.
 */
void test_validate_double_when_not_numeric(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("abc\n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be numeric. Please try again.");
}

/** 
 * Test input with extra characters after a valid number.
 */
void test_validate_double_when_extra_characters(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("5.5 abc\n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be a single numeric value. Please try again.");
}

/** 
 * Test empty input.
 */
void test_validate_double_when_empty_input(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("\n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be numeric. Please try again.");
}

/** 
 * Test input with leading and trailing spaces (valid case).
 */
void test_validate_double_when_spaces(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("   3.5   \n", 0.0, 10.0, &number, err_msg);

    assert_true(result);
    assert_double_equal(number, 3.5, 0.001);
}

/** 
 * Test input with only whitespace (invalid).
 */
void test_validate_double_when_only_whitespace(void **state) {
    double number;
    char err_msg[100];

    bool result = validate_double("   \n", 0.0, 10.0, &number, err_msg);

    assert_false(result);
    assert_string_equal(err_msg, "Entry must be numeric. Please try again.");
}

/**
 * Main function to run tests.
 */
int main(void) {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_validate_double_when_valid),
        cmocka_unit_test(test_validate_double_when_below_range),
        cmocka_unit_test(test_validate_double_when_at_lower_bound),
        cmocka_unit_test(test_validate_double_when_at_upper_bound),
        cmocka_unit_test(test_validate_double_when_above_range),
        cmocka_unit_test(test_validate_double_when_not_numeric),
        cmocka_unit_test(test_validate_double_when_extra_characters),
        cmocka_unit_test(test_validate_double_when_empty_input),
        cmocka_unit_test(test_validate_double_when_spaces),
        cmocka_unit_test(test_validate_double_when_only_whitespace),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
