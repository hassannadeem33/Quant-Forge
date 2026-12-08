#pragma once
#include <cmath>
int calcReturns(double p[], int n, double ret[])
{
    if (n < 2)
    {
        return 0;
    }

    for (int i = 1; i < n; i++)
    {
        if (p[i - 1] == 0)
        {
            ret[i - 1] = 0;   // cannot divide by zero
        }
        else
        {
            ret[i - 1] = (p[i] - p[i - 1]) / p[i - 1];
        }
    }
    return n - 1;
}
double calcMean(double a[], int n)
{
    if (n < 1)
    {
        return 0;
    }
    double sum = 0;
    for (int i = 0; i < n; i++)
    {
        sum = sum + a[i];
    }
    return sum / n;
}
double calcVariance(double a[], int n)
{
    if (n < 2)
    {
        return 0;
    }

    double mean = calcMean(a, n);
    double sum = 0;
    for (int i = 0; i < n; i++)
    {
        double diff = a[i] - mean;
        sum = sum + diff * diff;
    }
    return sum / (n - 1);
}
double calcStdDev(double a[], int n)
{
    return sqrt(calcVariance(a, n));
}
double annualReturn(double dailyMean, int tradingDays)
{
    return dailyMean * tradingDays;
}
double annualVolatility(double dailyVol, int tradingDays)
{
    return dailyVol * sqrt((double)tradingDays);
}
int findBestDay(double ret[], int n)
{
    if (n < 1)
    {
        return -1;
    }

    int best = 0;
    for (int i = 1; i < n; i++)
    {
        if (ret[i] > ret[best])
        {
            best = i;
        }
    }
    return best;
}
int findWorstDay(double ret[], int n)
{
    if (n < 1)
    {
        return -1;
    }

    int worst = 0;
    for (int i = 1; i < n; i++)
    {
        if (ret[i] < ret[worst])
        {
            worst = i;
        }
    }
    return worst;
}
double calcCovariance(double x[], double y[], int n)
{
    if (n < 2)
    {
        return 0;
    }

    double meanX = calcMean(x, n);
    double meanY = calcMean(y, n);
    double sum = 0;
    for (int i = 0; i < n; i++)
    {
        sum = sum + (x[i] - meanX) * (y[i] - meanY);
    }
    return sum / (n - 1);
}
double calcCorrelation(double x[], double y[], int n)
{
    if (n < 2)
    {
        return 0;
    }

    double sdX = calcStdDev(x, n);
    double sdY = calcStdDev(y, n);

    if (sdX == 0 || sdY == 0)
    {
        return 0;
    }

    double corr = calcCovariance(x, y, n) / (sdX * sdY);

    // tiny rounding errors can push it just past 1 or -1
    if (corr > 1)
    {
        corr = 1;
    }
    if (corr < -1)
    {
        corr = -1;
    }
    return corr;
}
double calcMaxDrawdown(double p[], int n, int &peakIndex, int &troughIndex)
{
    peakIndex = -1;
    troughIndex = -1;

    if (n < 1)
    {
        return 0;
    }

    int currentPeak = 0;   
    double worstDrop = 0;     
    peakIndex = 0;
    troughIndex = 0;
    for (int i = 1; i < n; i++)
    {
        if (p[i] > p[currentPeak])
        {
            currentPeak = i;  // new high
        }
        if (p[currentPeak] > 0)
        {
            double drop = (p[i] - p[currentPeak]) / p[currentPeak];
            if (drop < worstDrop)
            {
                worstDrop = drop;
                peakIndex = currentPeak;
                troughIndex = i;
            }
        }
    }
    return worstDrop;
}
bool canMovingAverage(int endDay, int window)
{
    if (window < 1 || endDay < 0)
    {
        return false;
    }
    return (endDay - window + 1 >= 0);
}
double calcMovingAverage(double p[], int n, int endDay, int window)
{
    if (endDay >= n)
    {
        return 0;             // would read outside the array
    }
    if (!canMovingAverage(endDay, window))
    {
        return 0;
    }

    double sum = 0;
    for (int i = endDay - window + 1; i <= endDay; i++)
    {
        sum = sum + p[i];
    }
    return sum / window;
}
double latestMovingAverage(double p[], int n, int window)
{
    return calcMovingAverage(p, n, n - 1, window);
}
