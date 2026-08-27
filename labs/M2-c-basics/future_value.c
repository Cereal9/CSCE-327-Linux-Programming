/*------------------------------------------------------------------
|
|
|       NAME        : Cesar Real
|       PROFESSOR   : Professor Alioa
|       CLASS       : CSCE 327 Linux Programming
|       DUE DATE    : Sunday Februrary 2, 2025 11:59
|       ASSIGNMENT  : Future value program
|
|
+------------------------------------------------------------------*/
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1


double future_value_calc(double monthly_investment, double interest_rate, int years, int n){
    return monthly_investment * ((pow(1 + interest_rate / n, n * years) - 1) / (interest_rate / n)) * (1 + interest_rate / n);
}



void info_results(double monthly_investment, double interest_rate, int years, double future_return, double arr[][2]){
    printf("Monthly Investment: $%.2f\n", monthly_investment);
    printf("Yearly Interest Rate: %.2f%%\n", interest_rate * 100);
    printf("Years: %d\n", years);
    printf("Future value after %d years is $%.2f.\n", years, future_return);

    printf("%-8s %-15s %s\n", "Year", "Accum Interest", "Value");
    printf("%-8s %-15s %s", "====","==============", "=====\n");   
    for (int i = 0 ; i<years ; i++){
        printf("%d \t", i+1);
        for (int j = 0 ; j < 2 ; j++){
            printf(" %-10.2f \t", arr[i][j]);
        }
        printf("\n");
    }
    
}


int is_valid_double(const char *str) {
    if (str == NULL || *str == '\0') {
        return EXIT_SUCCESS;
    }

    char *endptr;

    strtod(str, &endptr);

    if (*endptr != '\0' && *endptr != '\n') {
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE; 

}

int is_valid_integer(const char *str) {
    if (str == NULL || *str == '\0') {
        return EXIT_SUCCESS;
    }

    //might not need this
    if (*str == '+' || *str == '-') {
        str++;
    }

    // Check if the rest of the characters are valid
    while (*str) {
        if (!isdigit((unsigned char)*str)) {
            return EXIT_SUCCESS;
        }
        str++;
    }

    return EXIT_FAILURE;
}

void error_handling(char *argv[]){

    fprintf(stderr ,"Usage: %s <Monthly Investment> <Yearly Interest Rate> <Years>\n", argv[0]);
    printf("\n");
    printf("Monthly-Investment: numeric value in range [1, 1000] representing the amount invested each month.\n");
    printf("Annual-Interest-Rate: decimal value in range [1, 15] representing the annual interest rate.\n");
    printf("Number-of-Years: integer value in range [1, 50] representing the investment in years.\n");


}

int input_validation(char *argv[]){

    if (!is_valid_integer(argv[1])){
        printf("Error: Invalid input for monthly investment.\n");
        error_handling(argv);
        return EXIT_FAILURE;
    }

    else if (!is_valid_double(argv[2])){
        printf("Error: Invalid input for interest rate.\n");
        error_handling(argv);
        return EXIT_FAILURE;
    }

    else if (!is_valid_integer(argv[3])){
        printf("Error: Invalid input for years.\n");
        error_handling(argv);
        return EXIT_FAILURE;
    }
    else {
        return EXIT_SUCCESS;
    }
    

}


int range_validation(double monthly_investment, double interest_rate, int years){
    if (monthly_investment > 1000 || monthly_investment < 1){
        return EXIT_FAILURE;

    }
    if (interest_rate > 15 || monthly_investment < 1){
        return EXIT_FAILURE;

    }
    if (years > 50 || monthly_investment < 1){
        return EXIT_FAILURE;

    }
    return EXIT_SUCCESS;
}



int main(int argc, char *argv[]) {

    if(argc < 4){
        error_handling(argv);
        return EXIT_FAILURE;
    }
    
    if (input_validation(argv)==1){
        return EXIT_FAILURE;
    }


    char *stopstring;
    int n = 12;
    double monthly_investment = strtod(argv[1], &stopstring);
    double interest_rate = strtod(argv[2], &stopstring) / 100;
    int years = strtol(argv[3],&stopstring,10);
    double future_return = future_value_calc(monthly_investment, interest_rate, years, n);
    double results_storage[years][2];

    if (range_validation(monthly_investment, interest_rate, years) == 1){
        error_handling(argv);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < years ; i++){
        results_storage[i][0]=future_value_calc(monthly_investment, interest_rate, i+1, n) - (i+1)*n*100;
        results_storage[i][1]=future_value_calc(monthly_investment, interest_rate, i+1, n);
    }

    info_results(monthly_investment, interest_rate, years, future_return, results_storage);




    return EXIT_SUCCESS;
}
