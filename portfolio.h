// QuantForge - portfolio.h
// Step 1: tables of average returns and covariances for all loaded stocks.
// Step 2: return and risk of a portfolio, equal weights.
// (Minimum-risk and best-Sharpe weights are added in the next steps.)
//
// A "portfolio" is a list of weights, one per stock:
//   w[i] = share of the money in stock i  (0.25 means 25%)
//   weights are never negative and always add up to 1
//
// Conventions (from common.h): returns are decimals, all numbers are DAILY.
// Stock number s means the same stock in every array.
//
// Needs: common.h, data.h (to fill the arrays) and stats.h (calcReturns,
// calcMean, calcCovariance). Include this file AFTER stats.h.

#pragma once
#include "common.h"
#include "stats.h"
#include <cmath>


// ---------- tables made by buildStatsTables() ----------

double meanReturn[MAX_STOCKS];                 // average daily return of each stock
double covMatrix[MAX_STOCKS][MAX_STOCKS];      // covMatrix[i][j] = covariance of stock i and j
int numReturns = 0;                            // how many daily returns each stock has


// Fills returns[s], meanReturn[s] and covMatrix for all loaded stocks.
// Call it once after loadData(), and again whenever the data is reloaded.
void buildStatsTables() {
    numReturns = 0;
    if (numStocks < 1) return;

    // use the shortest stock so we never read past the end of any row
    int shortest = numDays[0];
    for (int s = 1; s < numStocks; s++) {
        if (numDays[s] < shortest) {
            shortest = numDays[s];
        }
    }
    if (shortest < 3) return;                  // too little data for covariance
    numReturns = shortest - 1;                 // n prices -> n - 1 returns

    for (int s = 0; s < numStocks; s++) {
        calcReturns(prices[s], numDays[s], returns[s]);
        meanReturn[s] = calcMean(returns[s], numReturns);
    }

    // covariance of every pair; the table is symmetric, so compute half of it
    for (int i = 0; i < numStocks; i++) {
        for (int j = i; j < numStocks; j++) {
            double c = calcCovariance(returns[i], returns[j], numReturns);
            covMatrix[i][j] = c;
            covMatrix[j][i] = c;
        }
    }
}


// ---------- return and risk of a portfolio ----------

// daily return of the portfolio = sum of weight * average return of each stock
double portfolioReturn(double w[], int n) {
    if (n < 1 || n > MAX_STOCKS) return 0.0;
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        sum = sum + w[i] * meanReturn[i];
    }
    return sum;
}

// daily variance of the portfolio = sum over all pairs of w[i] * w[j] * cov[i][j]
double portfolioVariance(double w[], int n) {
    if (n < 1 || n > MAX_STOCKS) return 0.0;
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            sum = sum + w[i] * w[j] * covMatrix[i][j];
        }
    }
    return sum;
}

// daily volatility of the portfolio (the square root of the variance)
double portfolioVolatility(double w[], int n) {
    double v = portfolioVariance(w, n);
    if (v < 0.0) v = 0.0;                      // tiny rounding error guard
    return sqrt(v);
}

// total of the weights (should be 1)
double weightTotal(double w[], int n) {
    double sum = 0.0;
    for (int i = 0; i < n; i++) {
        sum = sum + w[i];
    }
    return sum;
}


// ---------- equal weights ----------

// every stock gets the same share: 1 / n
void setEqualWeights(double w[], int n) {
    if (n < 1) return;
    for (int i = 0; i < n; i++) {
        w[i] = 1.0 / n;                        // 1.0, not 1 (integer division gives 0)
    }
}


// =====================================================================
// Step 3 and 4: finding good weights (minimum risk and best Sharpe)
// =====================================================================
//
// We do not solve any matrix equations. We use a simple search:
//   1. start with equal weights
//   2. pick two random stocks i and j and move a small amount of money
//      from i to j
//   3. if the portfolio got better, keep the move, otherwise undo it
//   4. repeat many times, making the moves smaller and smaller
// A move only takes money that stock i really has, so weights can never
// go negative, and the total always stays exactly 1.

#include <cstdlib>
#include <iomanip>

// daily Sharpe ratio: (daily return - daily risk-free rate) / daily volatility
double portfolioSharpeDaily(double w[], int n) {
    double vol = portfolioVolatility(w, n);
    if (vol <= 0.0) return 0.0;                // avoid dividing by zero
    double riskFreeDaily = RISK_FREE / TRADING_DAYS;
    return (portfolioReturn(w, n) - riskFreeDaily) / vol;
}

// lower score = better portfolio
//   mode 1: minimum risk   -> score is the variance
//   mode 2: best Sharpe    -> score is minus the Sharpe ratio
double portfolioScore(double w[], int n, int mode) {
    if (mode == 1) {
        return portfolioVariance(w, n);
    }
    return -portfolioSharpeDaily(w, n);
}

// Fills w[0..n-1] with the best weights found.
// mode 1 = minimum risk, mode 2 = best Sharpe. tries = how many moves to test.
void searchWeights(double w[], int n, int mode, int tries) {
    if (n < 1 || n > MAX_STOCKS) return;
    setEqualWeights(w, n);
    if (n == 1) return;

    srand(12345);                              // same seed -> same answer every run
    double best = portfolioScore(w, n, mode);
    double step = 0.05;                        // biggest move = 5% of the money
    int block = tries / 10;                    // make the moves smaller 10 times
    if (block < 1) block = 1;

    for (int t = 0; t < tries; t++) {
        int i = rand() % n;                    // give money away from stock i
        int j = rand() % n;                    // and add it to stock j
        if (i != j) {
            double amount = step * (rand() / (double)RAND_MAX);
            if (amount > w[i]) amount = w[i];  // cannot give more than it has
            if (amount > 0.0) {
                w[i] = w[i] - amount;
                w[j] = w[j] + amount;
                double score = portfolioScore(w, n, mode);
                if (score < best) {
                    best = score;              // better: keep the move
                } else {
                    w[i] = w[i] + amount;      // not better: undo it
                    w[j] = w[j] - amount;
                }
            }
        }
        if ((t + 1) % block == 0) {
            step = step / 2.0;                 // smaller moves as we get closer
        }
    }
}


// ---------- printing ----------

// prints the 8 biggest weights and the numbers of the portfolio
void printPortfolio(double w[], int n, string title) {
    cout << "\n" << title << "\n";

    bool used[MAX_STOCKS];
    for (int i = 0; i < n; i++) {
        used[i] = false;
    }

    int show = 8;
    if (n < show) show = n;
    cout << "  Biggest holdings:\n";
    for (int k = 0; k < show; k++) {
        int bestIndex = -1;
        for (int i = 0; i < n; i++) {
            if (!used[i] && (bestIndex == -1 || w[i] > w[bestIndex])) {
                bestIndex = i;
            }
        }
        used[bestIndex] = true;
        cout << "    " << setw(8) << left << names[bestIndex] << right
             << setw(7) << w[bestIndex] * 100 << "%\n";
    }

    int zeroCount = 0;
    for (int i = 0; i < n; i++) {
        if (w[i] < 0.0005) zeroCount++;        // less than 0.05%
    }
    cout << "  Stocks with almost no money: " << zeroCount << " of " << n << "\n";

    double dailyReturn = portfolioReturn(w, n);
    double dailyVol = portfolioVolatility(w, n);
    double sharpeYear = portfolioSharpeDaily(w, n) * sqrt((double)TRADING_DAYS);
    cout << "  Yearly return:      " << dailyReturn * TRADING_DAYS * 100 << "%\n";
    cout << "  Yearly volatility:  " << dailyVol * sqrt((double)TRADING_DAYS) * 100 << "%\n";
    cout << "  Sharpe ratio:       " << sharpeYear << "\n";
    cout << "  Weights add up to:  " << weightTotal(w, n) * 100 << "%\n";
}

// Builds the three portfolios from all loaded stocks and prints them.
// main.cpp's buildPortfolio() can simply call this.
void portfolioReport() {
    if (numStocks < 2) {
        cout << "\nNeed at least 2 stocks loaded.\n";
        return;
    }
    buildStatsTables();
    if (numReturns < 2) {
        cout << "\nNot enough price data.\n";
        return;
    }

    double w[MAX_STOCKS];

    cout << "\nPortfolio of all " << numStocks << " loaded stocks ("
         << numReturns << " daily returns)\n";
    cout << "Risk-free rate used: " << RISK_FREE * 100 << "% per year\n";

    setEqualWeights(w, numStocks);
    printPortfolio(w, numStocks, "1. Equal weights");

    searchWeights(w, numStocks, 1, 60000);
    printPortfolio(w, numStocks, "2. Minimum risk");

    searchWeights(w, numStocks, 2, 60000);
    printPortfolio(w, numStocks, "3. Best Sharpe ratio");

    cout << "\nNote: these weights come from past prices only and say nothing\n"
         << "about the future. The best-Sharpe portfolio is very sensitive to\n"
         << "the average returns of the past period.\n";
}
