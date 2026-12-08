#pragma once
#include <iostream>
#include <iomanip>
#include <cmath>
#include "common.h"

using namespace std;

// Helper: calculates simple moving average ending at index endIdx (inclusive)
// Uses ONLY prices[endIdx - window + 1] through prices[endIdx] -> zero lookahead
double calcSMA(const double priceArr[], int n, int endIdx, int window) {
    if (window <= 0 || endIdx < window - 1 || endIdx >= n) {
        return 0.0;
    }
    double sum = 0.0;
    for (int i = endIdx - window + 1; i <= endIdx; i++) {
        sum += priceArr[i];
    }
    return sum / window;
}

// Helper: calculates max drawdown from an equity curve array
double calcEquityMaxDrawdown(const double equity[], int n) {
    if (n <= 1) return 0.0;
    double peak = equity[0];
    double maxDD = 0.0;
    for (int i = 1; i < n; i++) {
        if (equity[i] > peak) {
            peak = equity[i];
        }
        if (peak > 0.0) {
            double dd = (equity[i] - peak) / peak;
            if (dd < maxDD) {
                maxDD = dd;
            }
        }
    }
    return maxDD;
}

// Helper: prints a clean summary of the backtest results
void printBacktestSummary(string strategyName, string stockName, double initialCapital,
                          double finalCapital, int totalTrades, int winningTrades,
                          double maxDD, int daysTested) {
    double totalReturn = 0.0;
    if (initialCapital > 0.0) {
        totalReturn = (finalCapital - initialCapital) / initialCapital;
    }

    double annualizedReturn = 0.0;
    if (daysTested > 1 && finalCapital > 0.0 && initialCapital > 0.0) {
        double years = (double)(daysTested - 1) / TRADING_DAYS;
        annualizedReturn = pow(finalCapital / initialCapital, 1.0 / years) - 1.0;
    }

    double winRate = 0.0;
    if (totalTrades > 0) {
        winRate = (double)winningTrades / totalTrades;
    }

    cout << fixed << setprecision(2);
    cout << "\n--------------------------------------------------\n";
    cout << "Backtest Report: " << strategyName << " (" << stockName << ")\n";
    cout << "--------------------------------------------------\n";
    cout << "Days simulated:     " << daysTested << "\n";
    cout << "Initial capital:    PKR " << initialCapital << "\n";
    cout << "Final capital:      PKR " << finalCapital << "\n";
    cout << "Total return:       " << totalReturn * 100.0 << "%\n";
    cout << "Annualized return:  " << annualizedReturn * 100.0 << "%\n";
    cout << "Max drawdown:       " << maxDD * 100.0 << "%\n";
    cout << "Completed trades:   " << totalTrades << "\n";
    cout << "Win rate:           " << winRate * 100.0 << "%\n";
    cout << "Transaction cost:   " << TRADE_COST * 100.0 << "% + "
         << SLIPPAGE * 100.0 << "% slippage per side\n";
    cout << "--------------------------------------------------\n";
}

// Strategy 1: Buy and Hold
// Buys on day 0 at close (with slippage + trade cost) and sells on day n-1
double backtestBuyAndHold(const double priceArr[], int n, double initialCapital,
                          int &totalTrades, int &winningTrades, double &maxDD) {
    totalTrades = 0;
    winningTrades = 0;
    maxDD = 0.0;

    if (n < 2 || initialCapital <= 0.0 || priceArr[0] <= 0.0) {
        return initialCapital;
    }

    double equity[MAX_DAYS];
    double costRate = TRADE_COST + SLIPPAGE;

    // Day 0: buy shares using only day 0 price
    double buyPrice = priceArr[0] * (1.0 + costRate);
    double shares = initialCapital / buyPrice;
    equity[0] = shares * priceArr[0];

    // Days 1 to n-2: mark-to-market daily equity
    for (int i = 1; i < n - 1; i++) {
        equity[i] = shares * priceArr[i];
    }

    // Day n-1: liquidate position at final day's price minus costs
    double sellPrice = priceArr[n - 1] * (1.0 - costRate);
    double finalCapital = shares * sellPrice;
    equity[n - 1] = finalCapital;

    totalTrades = 1;
    if (finalCapital > initialCapital) {
        winningTrades = 1;
    }

    maxDD = calcEquityMaxDrawdown(equity, n);
    return finalCapital;
}

// Strategy 2: SMA Crossover (Trend Following)
// On day i, computes fastSMA and slowSMA using prices[0..i] ONLY.
// Buys when fastSMA > slowSMA; sells when fastSMA < slowSMA.
double backtestSMACrossover(const double priceArr[], int n, int fastWindow, int slowWindow,
                            double initialCapital, int &totalTrades, int &winningTrades, double &maxDD) {
    totalTrades = 0;
    winningTrades = 0;
    maxDD = 0.0;

    if (n <= slowWindow || fastWindow <= 0 || slowWindow <= fastWindow || initialCapital <= 0.0) {
        return initialCapital;
    }

    double cash = initialCapital;
    double shares = 0.0;
    double entryCash = 0.0;
    double costRate = TRADE_COST + SLIPPAGE;
    double equity[MAX_DAYS];

    // Before slowWindow - 1, no signal is generated; hold 100% cash
    for (int i = 0; i < slowWindow - 1; i++) {
        equity[i] = cash;
    }

    for (int i = slowWindow - 1; i < n; i++) {
        if (priceArr[i] <= 0.0) {
            equity[i] = cash + shares * priceArr[i];
            continue;
        }

        // Strict causal calculation: uses only indices <= i
        double fastSMA = calcSMA(priceArr, n, i, fastWindow);
        double slowSMA = calcSMA(priceArr, n, i, slowWindow);

        // Buy signal: fast average crosses above slow average
        if (fastSMA > slowSMA && shares == 0.0) {
            entryCash = cash;
            double execPrice = priceArr[i] * (1.0 + costRate);
            shares = cash / execPrice;
            cash = 0.0;
        }
        // Sell signal: fast average drops below slow average
        else if (fastSMA < slowSMA && shares > 0.0) {
            double execPrice = priceArr[i] * (1.0 - costRate);
            cash = shares * execPrice;
            shares = 0.0;
            totalTrades++;
            if (cash > entryCash) {
                winningTrades++;
            }
        }

        equity[i] = cash + shares * priceArr[i];
    }

    // Close open position at the end of simulation if still holding
    if (shares > 0.0) {
        double execPrice = priceArr[n - 1] * (1.0 - costRate);
        cash = shares * execPrice;
        shares = 0.0;
        totalTrades++;
        if (cash > entryCash) {
            winningTrades++;
        }
        equity[n - 1] = cash;
    }

    maxDD = calcEquityMaxDrawdown(equity, n);
    return cash;
}

// Strategy 3: Mean Reversion (Z-Score / Standard Deviation Band)
// On day i, computes rolling mean & std dev using prices[i - window + 1 .. i].
// Buys when price drops below (mean - threshold * stdDev), exits when price >= mean.
double backtestMeanReversion(const double priceArr[], int n, int window, double zThreshold,
                             double initialCapital, int &totalTrades, int &winningTrades, double &maxDD) {
    totalTrades = 0;
    winningTrades = 0;
    maxDD = 0.0;

    if (n <= window || window < 2 || zThreshold <= 0.0 || initialCapital <= 0.0) {
        return initialCapital;
    }

    double cash = initialCapital;
    double shares = 0.0;
    double entryCash = 0.0;
    double costRate = TRADE_COST + SLIPPAGE;
    double equity[MAX_DAYS];

    for (int i = 0; i < window - 1; i++) {
        equity[i] = cash;
    }

    for (int i = window - 1; i < n; i++) {
        if (priceArr[i] <= 0.0) {
            equity[i] = cash;
            continue;
        }

        // Rolling mean using ONLY days [i - window + 1 .. i]
        double mean = calcSMA(priceArr, n, i, window);

        // Rolling sample standard deviation using ONLY days [i - window + 1 .. i]
        double sqDiffSum = 0.0;
        for (int j = i - window + 1; j <= i; j++) {
            double diff = priceArr[j] - mean;
            sqDiffSum += diff * diff;
        }
        double stdDev = sqrt(sqDiffSum / (window - 1));

        if (stdDev > 0.0) {
            double zScore = (priceArr[i] - mean) / stdDev;

            // Oversold: buy when zScore <= -zThreshold
            if (zScore <= -zThreshold && shares == 0.0) {
                entryCash = cash;
                double execPrice = priceArr[i] * (1.0 + costRate);
                shares = cash / execPrice;
                cash = 0.0;
            }
            // Reverted back to or above rolling mean: take profit / exit
            else if (zScore >= 0.0 && shares > 0.0) {
                double execPrice = priceArr[i] * (1.0 - costRate);
                cash = shares * execPrice;
                shares = 0.0;
                totalTrades++;
                if (cash > entryCash) {
                    winningTrades++;
                }
            }
        }

        equity[i] = cash + shares * priceArr[i];
    }

    if (shares > 0.0) {
        double execPrice = priceArr[n - 1] * (1.0 - costRate);
        cash = shares * execPrice;
        shares = 0.0;
        totalTrades++;
        if (cash > entryCash) {
            winningTrades++;
        }
        equity[n - 1] = cash;
    }

    maxDD = calcEquityMaxDrawdown(equity, n);
    return cash;
}

// Strategy 4: Momentum Breakout (N-Day High / Low Channel)
// On day i, checks highest high and lowest low of the PREVIOUS lookback days: [i - lookback .. i - 1].
// Buys on upside breakout above prior lookback high; sells on breakdown below prior lookback low.
double backtestMomentumBreakout(const double priceArr[], int n, int lookback,
                                double initialCapital, int &totalTrades, int &winningTrades, double &maxDD) {
    totalTrades = 0;
    winningTrades = 0;
    maxDD = 0.0;

    if (n <= lookback || lookback < 2 || initialCapital <= 0.0) {
        return initialCapital;
    }

    double cash = initialCapital;
    double shares = 0.0;
    double entryCash = 0.0;
    double costRate = TRADE_COST + SLIPPAGE;
    double equity[MAX_DAYS];

    for (int i = 0; i < lookback; i++) {
        equity[i] = cash;
    }

    for (int i = lookback; i < n; i++) {
        if (priceArr[i] <= 0.0) {
            equity[i] = cash;
            continue;
        }

        // Find highest and lowest prices strictly BEFORE day i: indices [i - lookback .. i - 1]
        double highestPrev = priceArr[i - lookback];
        double lowestPrev = priceArr[i - lookback];
        for (int j = i - lookback + 1; j <= i - 1; j++) {
            if (priceArr[j] > highestPrev) highestPrev = priceArr[j];
            if (priceArr[j] < lowestPrev) lowestPrev = priceArr[j];
        }

        // Breakout above previous N-day high -> Buy
        if (priceArr[i] > highestPrev && shares == 0.0) {
            entryCash = cash;
            double execPrice = priceArr[i] * (1.0 + costRate);
            shares = cash / execPrice;
            cash = 0.0;
        }
        // Breakdown below previous N-day low -> Sell
        else if (priceArr[i] < lowestPrev && shares > 0.0) {
            double execPrice = priceArr[i] * (1.0 - costRate);
            cash = shares * execPrice;
            shares = 0.0;
            totalTrades++;
            if (cash > entryCash) {
                winningTrades++;
            }
        }

        equity[i] = cash + shares * priceArr[i];
    }

    if (shares > 0.0) {
        double execPrice = priceArr[n - 1] * (1.0 - costRate);
        cash = shares * execPrice;
        shares = 0.0;
        totalTrades++;
        if (cash > entryCash) {
            winningTrades++;
        }
        equity[n - 1] = cash;
    }

    maxDD = calcEquityMaxDrawdown(equity, n);
    return cash;
}

// Interactive runner called from main.cpp -> runBacktest()
void runBacktestMenu(int stockIndex) {
    if (stockIndex < 0 || stockIndex >= numStocks) {
        cout << "Invalid stock selection.\n";
        return;
    }

    int n = numDays[stockIndex];
    if (n < 30) {
        cout << "Not enough historical data for " << names[stockIndex]
             << " (need at least 30 days, found " << n << ").\n";
        return;
    }

    double initialCapital = 100000.0;
    cout << "\nEnter starting capital in PKR (e.g., 100000): ";
    cin >> initialCapital;
    if (cin.fail() || initialCapital <= 0.0) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid amount. Defaulting to PKR 100,000.\n";
        initialCapital = 100000.0;
    }

    cout << "\nSelect a Backtesting Strategy for " << names[stockIndex] << ":\n";
    cout << "1. Buy & Hold (Benchmark)\n";
    cout << "2. SMA Crossover (10-day / 30-day)\n";
    cout << "3. Mean Reversion (20-day Z-Score <= -1.5)\n";
    cout << "4. Momentum Breakout (20-day High/Low Channel)\n";
    cout << "5. Compare All 4 Strategies\n";
    cout << "Choice: ";

    int stratChoice = 1;
    cin >> stratChoice;
    if (cin.fail() || stratChoice < 1 || stratChoice > 5) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid choice. Running Buy & Hold.\n";
        stratChoice = 1;
    }

    int trades = 0, wins = 0;
    double maxDD = 0.0, finalCap = initialCapital;

    if (stratChoice == 1 || stratChoice == 5) {
        finalCap = backtestBuyAndHold(prices[stockIndex], n, initialCapital, trades, wins, maxDD);
        printBacktestSummary("Buy & Hold", names[stockIndex], initialCapital, finalCap, trades, wins, maxDD, n);
    }
    if (stratChoice == 2 || stratChoice == 5) {
        finalCap = backtestSMACrossover(prices[stockIndex], n, 10, 30, initialCapital, trades, wins, maxDD);
        printBacktestSummary("SMA Crossover (10/30)", names[stockIndex], initialCapital, finalCap, trades, wins, maxDD, n);
    }
    if (stratChoice == 3 || stratChoice == 5) {
        finalCap = backtestMeanReversion(prices[stockIndex], n, 20, 1.5, initialCapital, trades, wins, maxDD);
        printBacktestSummary("Mean Reversion (20d, Z=-1.5)", names[stockIndex], initialCapital, finalCap, trades, wins, maxDD, n);
    }
    if (stratChoice == 4 || stratChoice == 5) {
        finalCap = backtestMomentumBreakout(prices[stockIndex], n, 20, initialCapital, trades, wins, maxDD);
        printBacktestSummary("Momentum Breakout (20d)", names[stockIndex], initialCapital, finalCap, trades, wins, maxDD, n);
    }
}
