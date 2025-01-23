/*-------------------------------------------------------------------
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


double future_value_calc(double monthly_investment, double interest_rate, int years, int n){
    return monthly_investment * ((pow(1 + interest_rate / n, n * years) - 1) / (interest_rate / n)) * (1 + interest_rate / n);
}



int error_handling(int argc, char *argv[]){
    if(argc < 4){
        printf("Usage: %s <Monthly Investment> <Yearly Interest Rate> <Years>\n", argv[0]);
        printf("\n");
        printf("Monthly-Investment: numeric value in range [1, 1000] representing the amount invested each month.");
        printf("Annual-Interest-Rate: decimal value in range [1, 15] representing the annual interest rate.");
        printf("Number-of-Years: integer value in range [1, 50] representing the investment in years.");
        return 1;
    }
    return 0;

}


void info_results(double monthly_investment, double interest_rate, int years, double future_return, double arr[][2]){
    printf("Monthly Investment: $%.2f\n", monthly_investment);
    printf("Yearly Interest Rate: %.2f%%\n", interest_rate * 100);
    printf("Years: %d\n", years);
    printf("Future value after %d years is $%.2f.\n", years, future_return);

    printf("%-8s %-15s %s\n", "Year", "Accum Interest", "Value");
    printf("================================\n");   
    for (int i = 0 ; i<years ; i++){
        printf("%d \t", i+1);
        for (int j = 0 ; j < 2 ; j++){
            printf(" %-10.2f \t", arr[i][j]);
        }
        printf("\n");
    }
    
}





int main(int argc, char *argv[]) {

    error_handling(argc,argv);

    char *stopstring;
    int n = 12;
    double monthly_investment = strtod(argv[1], &stopstring);
    double interest_rate = strtod(argv[2], &stopstring) / 100;
    int years = strtol(argv[3],&stopstring,10);
    double future_return = future_value_calc(monthly_investment, interest_rate, years, n);
    double results_storage[years][2];

    for (int i = 0; i < years ; i++){
        results_storage[i][0]=future_value_calc(monthly_investment, interest_rate, i+1, n) - (i+1)*n*100;
        results_storage[i][1]=future_value_calc(monthly_investment, interest_rate, i+1, n);
    }

    info_results(monthly_investment, interest_rate, years, future_return, results_storage);




    return 0;
}
