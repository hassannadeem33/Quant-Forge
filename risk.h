#pragma once
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;
const int RISK_MAX_DAYS = 1000;
const int RISK_TRADING_DAYS = 252;
const double RISK_FREE_RATE=0.11; 
const double RISK_CONFIDENCE=0.95;
const int RISK_MC_MAX_PATHS = 20000;  
double riskMean(double a[],int n)
{
if (n<=0)
{
    return 0.0;
}
double sum=0.0;
for (int i=0; i<n; i++)
{
    sum+=a[i];
}
return sum/n;
} 
double riskCovariance(double a[],double b[],int n)
{
    if (n <= 2)
    {
        return 0.0;
    }
    double meanA = riskMean(a, n);
    double meanB = riskMean(b, n);
    double sum = 0.0;
    for (int i = 0; i < n; i++)
    {
        sum += (a[i] - meanA) * (b[i] - meanB);
    }
    return sum / (n - 1);
}
double riskStdDev(double a[],int n)
{
    if (n <= 2)
    {
        return 0.0;
    }
    return sqrt(riskCovariance(a, a, n));
}
void riskSortWorst(double a[],int n,int k)
{
    if (k > n)
    {
        k = n;
    }
    for (int i = 0; i < k; i++)
    {
        int smallest = i;
        for (int j = i + 1; j < n; j++)
        {
            if (a[j] < a[smallest])
            {
                smallest = j;
            }
        }
        if (smallest != i)
        {
            double temp = a[i];
            a[i] = a[smallest];
            a[smallest] = temp;
        }
    }
}
int riskTailCount(int n,double confidence)
{
    int k=(int)((1.0 -confidence)*n+0.000001);
    if (k<1)
    {
        k=1;
    }
    if (k>n)
    {
        k=n;
    }
    return k;
}
double riskZScore(double confidence)
{
    double confs[5]={0.90, 0.95, 0.975, 0.99, 0.995};
     double zs[5] = {1.282, 1.645, 1.960, 2.326, 2.576};
    int best = 0;
    double bestDiff = 100.0;
    for (int i = 0; i < 5; i++)
    {
        double diff = confidence - confs[i];
        if (diff < 0)
            diff = -diff;
        if (diff < bestDiff)
        {
            bestDiff = diff;
            best = i;
        }
    }
    return zs[best];
}
double riskUniform()
{
    double a = rand();
    double b = rand();
    double big = RAND_MAX + 1.0;
    return (a + b / big + 0.5 / big) / big;
}
double riskRandomNormal()
{
    double u1 = riskUniform();
    double u2 = riskUniform();
    return sqrt(-2.0 * log(u1)) * cos(2.0 * 3.14159265358979 * u2);
}
double riskAnnualReturn(double r[], int n)
{
    return riskMean(r, n) * RISK_TRADING_DAYS;
}
double riskAnnualVolatility(double r[], int n)
{
    return riskStdDev(r, n) * sqrt((double)RISK_TRADING_DAYS);
}
double downsideDeviation(double r[], int n, double target)
{
    if (n <= 0)
    {
        return 0.0;
    }
    double sum = 0.0;
    for (int i = 0; i < n; i++)
    {
        double d = r[i] - target;
        if (d < 0.0)
            sum = sum + d * d;
    }
    return sqrt(sum / n);
}
double riskMaxDrawdown(double r[], int n)
{
    double value = 1.0;
    double peak = 1.0;
    double worst = 0.0;
    for (int i = 0; i < n; i++)
    {
        value = value * (1.0 + r[i]);
        if (value > peak)
            peak = value;
        double drawdown = value / peak - 1.0;
        if (drawdown < worst)
            worst = drawdown;
    }
    return worst;
}
double historicalVaR(double r[], int n, double confidence)
{
    if (n < 1)
        return 0.0;
    double sorted[RISK_MAX_DAYS];
    int total = n;
    if (total > RISK_MAX_DAYS)
        total = RISK_MAX_DAYS;
    for (int i = 0; i < total; i++)
        sorted[i] = r[i];

    int k = riskTailCount(total, confidence);
    int index = k;
    if (index > total - 1)
        index = total - 1;
    riskSortWorst(sorted, total, index + 1);
    return -sorted[index];
}
double historicalCVaR(double r[], int n, double confidence)
{
    if (n < 1){
        return 0.0; }
    double sorted[RISK_MAX_DAYS];
    int total = n;
    if (total > RISK_MAX_DAYS){
        total = RISK_MAX_DAYS; }
    for (int i = 0; i < total; i++){
        sorted[i] = r[i]; }
    int k = riskTailCount(total, confidence);
    riskSortWorst(sorted, total, k);
    double sum = 0.0;
    for (int i = 0; i < k; i++)
        sum = sum + sorted[i];
    return -sum / k;
}
double parametricVaR(double r[], int n, double confidence)
{
    if (n < 2)
        return 0.0;
    return riskZScore(confidence) * riskStdDev(r, n) - riskMean(r, n);
}


void monteCarloRisk(double r[], int n, int horizonDays,int paths,double confidence,int seed,double &var,double &cvar,double &expectedReturn,double &probLoss)
{
    var = 0.0;
    cvar = 0.0;
    expectedReturn = 0.0;
    probLoss = 0.0;
    if (n < 2 || horizonDays < 1 || paths < 1)
        return;
    if (paths > RISK_MC_MAX_PATHS)
        paths = RISK_MC_MAX_PATHS;
    double mu = riskMean(r, n);
    double sd = riskStdDev(r, n);
    double outcome[RISK_MC_MAX_PATHS];
    srand(seed);                   
    for (int p = 0; p < paths; p++)
    {
        double growth = 1.0;
        for (int d = 0; d < horizonDays; d++)
        {
            double dayReturn = mu + sd * riskRandomNormal();
            if (dayReturn < -1.0)
                dayReturn = -1.0;    
            growth = growth * (1.0 + dayReturn);
        }
        outcome[p] = growth - 1.0;     
    }
    double sum = 0.0;
    int losses = 0;
    for (int p = 0; p < paths; p++)
    {
        sum = sum + outcome[p];
        if (outcome[p] < 0.0)
            losses++;
    }
    expectedReturn = sum / paths;
    probLoss = (double)losses / paths;
    int k = riskTailCount(paths, confidence);
    int index = k;
    if (index > paths - 1)
        index = paths - 1;
    riskSortWorst(outcome, paths, index + 1);
    var = -outcome[index];
    double tailSum = 0.0;
    for (int i = 0; i < k; i++)
        tailSum = tailSum + outcome[i];
    cvar = -tailSum / k;
}
double sharpeRatio(double r[], int n, double rf)
{
    double sd = riskStdDev(r, n);
    if (sd == 0.0)
        return 0.0;              
    double dailyRf = rf / RISK_TRADING_DAYS;
    return (riskMean(r, n) - dailyRf) / sd * sqrt((double)RISK_TRADING_DAYS);
}
double sortinoRatio(double r[], int n, double rf)
{
    double dailyRf = rf / RISK_TRADING_DAYS;
    double dd = downsideDeviation(r, n, dailyRf);
    if (dd == 0.0)
        return 0.0;
    return (riskMean(r, n) - dailyRf) / dd * sqrt((double)RISK_TRADING_DAYS);
}
double calcBeta(double stock[], double market[], int n)
{
    if (n < 2)
        return 0.0;
    double marketVariance = riskCovariance(market, market, n);
    if (marketVariance == 0.0)
        return 0.0;                     // avoid dividing by zero
    return riskCovariance(stock, market, n) / marketVariance;
}
void portfolioReturns(double allReturns[][RISK_MAX_DAYS], double weights[],
                      int stocks, int days, double result[])
{
    if (stocks < 1 || days < 1)
        return;
    for (int t = 0; t < days; t++)
    {
        double sum = 0.0;
        for (int i = 0; i < stocks; i++)
            sum = sum + weights[i] * allReturns[i][t];
        result[t] = sum;
    }
}
double stressMarketCrash(double betas[], double weights[], int n, double marketShock)
{
    double total = 0.0;
    for (int i = 0; i < n; i++)
        total = total + weights[i] * betas[i] * marketShock;
    return total;
}
double stressWorstWindow(double r[], int n, int windowDays)
{
    if (windowDays < 1 || n < windowDays)
        return 0.0;
    double worst = 1000.0;
    for (int start = 0; start + windowDays <= n; start++)
    {
        double growth = 1.0;
        for (int i = start; i < start + windowDays; i++)
            growth = growth * (1.0 + r[i]);
        if (growth - 1.0 < worst)
            worst = growth - 1.0;
    }
    return worst;
}
double stressDoubleVolatilityVaR(double r[], int n, double confidence)
{
    if (n < 2)
        return 0.0;
    return riskZScore(confidence) * 2.0 * riskStdDev(r, n) - riskMean(r, n);
}
void printRiskReport(string name, double r[], int n, double market[],
                     int hasMarket, double valuePKR)
{
    if (n < 2)
    {
        cout << "Risk report: not enough data for " << name << endl;
        return;
    }
    cout.setf(ios::fixed);
    cout.precision(2);
    double rf = RISK_FREE_RATE;
    cout << endl << "===== RISK REPORT: " << name << " =====" << endl;
    cout << "Days of data        : " << n << endl;
    cout << "Invested            : " << valuePKR << " PKR" << endl;
    cout << "Risk-free rate      : " << rf * 100 << " % per year" << endl << endl;
    cout << "=======> Return and risk <=======" << endl;
    cout << "Annual return       : " << riskAnnualReturn(r, n) * 100 << " %" << endl;
    cout << "Annual volatility   : " << riskAnnualVolatility(r, n) * 100 << " %" << endl;
    cout << "Max drawdown        : " << riskMaxDrawdown(r, n) * 100 << " %" << endl;
    cout.precision(3);
    cout << "Sharpe ratio        : " << sharpeRatio(r, n, rf) << endl;
    cout << "Sortino ratio       : " << sortinoRatio(r, n, rf) << endl;
    if (hasMarket == 1)
        cout << "Beta vs market      : " << calcBeta(r, market, n) << endl;
    else
        cout << "Beta vs market      : not available (no market data)" << endl;
    cout.precision(2);

    cout << endl << "=======> 1-day VaR and CVaR (loss % and loss in PKR) <=======" << endl;
    double confs[2];
    confs[0] = RISK_CONFIDENCE;
    confs[1] = 0.99;
    for (int c = 0; c < 2; c++)
    {
        double conf = confs[c];
        double h = historicalVaR(r, n, conf);
        double hc = historicalCVaR(r, n, conf);
        double p = parametricVaR(r, n, conf);
        double mcVar, mcCvar, mcExp, mcProb;
        monteCarloRisk(r, n, 1, 10000, conf, 12345, mcVar, mcCvar, mcExp, mcProb);

        cout << "[" << conf * 100 << "% confidence]" << endl;
        cout << "  Historical VaR    : " << h * 100 << " %\t" << h * valuePKR << " PKR" << endl;
        cout << "  Historical CVaR   : " << hc * 100 << " %\t" << hc * valuePKR << " PKR" << endl;
        cout << "  Parametric VaR    : " << p * 100 << " %\t" << p * valuePKR << " PKR" << endl;
        cout << "  Monte Carlo VaR   : " << mcVar * 100 << " %\t" << mcVar * valuePKR << " PKR" << endl;
        cout << "  Monte Carlo CVaR  : " << mcCvar * 100 << " %\t" << mcCvar * valuePKR << " PKR" << endl;
    }

    cout << endl << "=======> Monte Carlo: next 20 trading days (10,000 simulations) <=======" << endl;
    double v20, cv20, exp20, prob20;
    monteCarloRisk(r, n, 20, 10000, RISK_CONFIDENCE, 12345, v20, cv20, exp20, prob20);
    cout << "Expected return :   " << exp20 * 100 << " %" << endl;
    cout << "VaR:   " << v20 * 100 << " %\t" << v20 * valuePKR << " PKR" << endl;
    cout << "CVaR :   " << cv20 * 100 << " %\t" << cv20 * valuePKR << " PKR" << endl;
    cout << "Chance of a loss:   " << prob20 * 100 << " %" << endl;

    cout << endl << "=======> Stress tests <=======" << endl;
    if (n >= 10)
    {
        double w10 = stressWorstWindow(r, n, 10);
        cout << "Worst real 10 days  : " << w10 * 100 << " %\t" << w10 * valuePKR << " PKR" << endl;
    }
    double dv = stressDoubleVolatilityVaR(r, n, RISK_CONFIDENCE);
    cout << "VaR if volatility x2: " << dv * 100 << " %\t" << dv * valuePKR << " PKR" << endl;
    if (hasMarket == 1)
    {
        double crash = calcBeta(r, market, n) * -0.20;
        cout << "Market falls 20%    : " << crash * 100 << " %\t" << crash * valuePKR << " PKR" << endl;
    }
    cout << "==========================================" << endl;
}
