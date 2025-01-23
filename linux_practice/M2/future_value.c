#include <stdio.h>
#include <stdlib.h>
#include <math.h>

double future_value_calc(double monthly_investment, double interest_rate, double years, int n){
    return monthly_investment * ((pow(1 + interest_rate / n, n * years) - 1) / (interest_rate / n)) * (1 + interest_rate / n);
}



int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage: %s <Monthly Investment> <Yearly Interest Rate> <Years>\n", argv[0]);
        return 1;
    }
    char *stopstring;
    double monthly_investment = strtod(argv[1], &stopstring);
    double interest_rate = strtod(argv[2], &stopstring) / 100;
    double years = strtod(argv[3], &stopstring);
    int n = 12;
    double future_return = future_value_calc(monthly_investment, interest_rate, years, n);
    printf("Monthly Investment: $%.2f\n", monthly_investment);
    printf("Yearly Interest Rate: %.2f%%\n", interest_rate * 100);
    printf("Years: %.0f\n", years);
    printf("Future value after %.0f years is $ %.2f.\n", years, future_return);

    for (int i = 0; i < years ; i++){
        printf("%d \t %.2f \t %.2f \n", i+1, (future_value_calc(monthly_investment, interest_rate, i+1, n) - (i+1)*n*100), future_value_calc(monthly_investment, interest_rate, i+1, n));
    }




    return 0;
}
