//montecarlo stimulation 
//needs the stats.h by abdullah
#pragma once
#include "common.h"
#include "stats.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>

const int MC_MAX_PATHS = 20000;     
const int MC_SEED = 42;             
const double MC_PI = 3.14159265358979323846;
double mcFinal[MC_MAX_PATHS];       //end price

// random number generation FUNCTION  
double randomUniform() {
    double a = rand() / (RAND_MAX + 1.0);
    double b = rand() / (RAND_MAX + 1.0);
    double u = a + b / (RAND_MAX + 1.0);
    if (u <= 0.0) {
        u = 1.0 / (RAND_MAX + 1.0);     // never return exactly 0 edge case  }
    return u; } }
// random number from the bell curve Box-Muller method FUNCTION
double randomNormal() {
    double u1 = randomUniform();
    double u2 = randomUniform();
    return sqrt(-2.0 * log(u1)) * cos(2.0 * MC_PI * u2);}

//sorting and percentiles
// sorts a from the smallest to the largest (insertion sort) FUNCTION 
void mcSort(double a[], int n) {
    for (int i = 1; i < n; i++) {
        double value = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > value) {
            a[j + 1] = a[j];
            j--; }
       a[j + 1] = value; } }

// value below which a fraction q (0 to 1) of the SORTED array lies FUNCTION 
double mcPercentile(double sorted[], int n, double q) {
    if (n < 1) return 0.0;
    int index = (int)(q * (n - 1));
    if (index < 0) index = 0;
    if (index > n - 1) index = n - 1;
    return sorted[index]; } 
//simulation and its report
// s is stock number
// days= how many trading days to simulate,
// paths=how many futures, driftMode=1

//MAIN FUNCTION OF MODULE 
void monteCarloReport(int s, int days, int paths, int driftMode) {
    if (s < 0 || s >= numStocks) {
        cout << "\nNo such stock.\n";
        return; }
    int n = numDays[s];
    if (n < 30) {
        cout << "\nNot enough price data for " << names[s] << ".\n";
        return; }
    if (days < 1) days = 1;
    if (paths < 100) paths = 100;
    if (paths > MC_MAX_PATHS) paths = MC_MAX_PATHS;

    //daily log returns 
    double logRet[MAX_DAYS];
    int count = 0;
    for (int i = 1; i < n; i++) {
        if (prices[s][i - 1] > 0 && prices[s][i] > 0) {
            logRet[count] = log(prices[s][i] / prices[s][i - 1]);
            count++; } }
    double meanLog = calcMean(logRet, count);
    double sigma = calcStdDev(logRet, count);        //daily volatility
    if (sigma <= 0.0) {
        cout << "\nThis stock never changes price, nothing to simulate.\n";
        return; }

    //daily drift of the log price
    //mode 1 is average daily log return of the past
    //mode 2 is risk-free rate (double drift included)  
    double drift;
    if (driftMode == 1) {
        drift = meanLog;
    } else {
        drift = RISK_FREE / TRADING_DAYS - 0.5 * sigma * sigma; }
    double startPrice = prices[s][n - 1];      //last real price calculated
    
    // simulation decision for each day uses only the price of the
    //  day before plus a new random number (taken from srand function)
    srand(MC_SEED);
    double sumDrawdown = 0.0;
    for (int p = 0; p < paths; p++) {
        double price = startPrice;
        double peak = startPrice;
        double worstDrawdown = 0.0;
        for (int d = 0; d < days; d++) {
            price = price * exp(drift + sigma * randomNormal());
            if (price > peak) {
                peak = price; }
            double drawdown = price / peak - 1.0;
            if (drawdown < worstDrawdown) {
                worstDrawdown = drawdown; } }
        mcFinal[p] = price;
        sumDrawdown = sumDrawdown + worstDrawdown; }

    //summary below
    double average = calcMean(mcFinal, paths);
    double spread = calcStdDev(mcFinal, paths);
    double stdError = spread / sqrt((double)paths);
    double theory = startPrice * exp((drift + 0.5 * sigma * sigma) * days);
    int lossCount = 0;
    int bigGainCount = 0;
    for (int p = 0; p < paths; p++) {
        if (mcFinal[p] < startPrice) lossCount++;
        if (mcFinal[p] > 1.2 * startPrice) bigGainCount++; }

    mcSort(mcFinal, paths);                           //smallest first

    int tail = (int)((1.0 - CONFIDENCE) * paths);     //the worst 5% of futures, from the possibility 
    if (tail < 1) tail = 1;
    double varReturn = mcFinal[tail - 1] / startPrice - 1.0;
    double tailSum = 0.0;
    for (int p = 0; p < tail; p++) {
        tailSum = tailSum + (mcFinal[p] / startPrice - 1.0); }
    double cvarReturn = tailSum / tail;

    //printing information
    cout << "\nMonte Carlo: " << names[s] << "\n";
    cout << "Simulated futures: " << paths << "   Days ahead: " << days << "\n";
    cout << "Starting price (last real close): " << startPrice << "\n";
    cout << "Past daily volatility: " << sigma * 100 << "%   (yearly "
         << sigma * sqrt((double)TRADING_DAYS) * 100 << "%)\n";
    if (driftMode == 1) {
        cout <<"Drift: average growth of the past, " << drift * TRADING_DAYS * 100
             <<"% a year (log growth)\n";
    } else {
        cout << "Drift: risk-free rate, " << RISK_FREE * 100 << "% a year\n";}

    cout << "\nEnd price after " << days << " days:\n";
    cout << "Average: " << average << "(+/- " << stdError << "standard error)\n";
    cout << "Expected by the formula: " << theory << "   (should be close to the average)\n";
    cout << "Median: " << mcPercentile(mcFinal, paths, 0.50) << "\n";
    cout << "Lowest:  " << mcFinal[0] << "\n";
    cout << "Highest:  " << mcFinal[paths - 1] << "\n";
    cout << "5th percentile: " << mcPercentile(mcFinal, paths, 0.05) << "\n";
    cout << "25th percentile:" << setw(8) << mcPercentile(mcFinal, paths, 0.25) << "\n";
    cout << "75th percentile:" << setw(8) << mcPercentile(mcFinal, paths, 0.75) << "\n";
    cout << "95th percentile:" << setw(8) << mcPercentile(mcFinal, paths, 0.95) << "\n";

    cout << "\nChances:\n";
    cout << "Ends below the start price: " << 100.0 * lossCount / paths << "%\n";
    cout << "Gains more than 20%:" << 100.0 * bigGainCount / paths << "%\n";
    cout << "Worst 5% of futures end at: " << varReturn * 100 << "% or lower\n";
    cout << "Average of those worst 5%: " << cvarReturn * 100 << "%\n";
    cout << "Average worst drop on the way:" << setw(7) << sumDrawdown / paths * 100 << "%\n";
    
    //text histogram of the end prices from lowest to highest
    double low = mcFinal[0];
    double high = mcFinal[paths - 1];
    double width = (high - low) / 10.0;
    int bucket[10];
    for (int b = 0; b < 10; b++) {
        bucket[b] = 0; }
    if (width > 0.0) {
        for (int p = 0; p < paths; p++) {
            int b = (int)((mcFinal[p] - low) / width);
            if (b > 9) b = 9;     //highest value going in the last slice
            bucket[b]++; }
    } else {
        bucket[0] = paths; }
    int biggest = 1;
    for (int b = 0; b < 10; b++) {
        if (bucket[b] > biggest) biggest = bucket[b]; }
    cout << "\nEnd price histogram:\n";
    for (int b = 0; b < 10; b++) {
        cout << "  " << setw(8) << low + b * width << " - " << setw(8) << low + (b + 1) * width << " | ";
        int bars = bucket[b] * 40 / biggest;
        for (int k = 0; k < bars; k++) {
            cout << "#"; }
        cout << " " << bucket[b] << "\n"; }

    cout << "\nNote: this is only a what-if based on the past size of the price\n"
         << "swings. Real prices have sudden jumps that this model cannot make.\n"; }
