// QuantForge - main.cpp
// Team Sprocketeers, CS-110
//
// Compile only this file:  g++ -std=c++17 -Wall main.cpp -o quantforge
// Run from the QuantForge folder so "data/" can be found.
//
// Data loading lives in data.h. Right now the menu, loading and error checks work.
// When a teammate pushes their file, remove the // in front of
// its #include and in front of the lines marked UNCOMMENT.

#include <iostream>
#include <iomanip>
#include <cmath>
#include "common.h"


//#include "data.h"    
// #include "stats.h"        // UNCOMMENT when Abdullah pushes stats.h
// #include "risk.h"         // UNCOMMENT when Abdullah pushes risk.h
// #include "portfolio.h"    // UNCOMMENT when Huzaifa pushes portfolio.h
// #include "backtest.h"     // UNCOMMENT when backtest.h is ready
// #include "montecarlo.h"   // UNCOMMENT when Huzaifa pushes montecarlo.h

using namespace std;

//input helpers

// asks until the user types a whole number between low and high
int readInt(string prompt, int low, int high) {
    int x;
    while (true) {
        cout << prompt;
        cin >> x;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Please type a number.\n";
        } else if (x < low || x > high) {
            cout << "Type a number from " << low << " to " << high << ".\n";
        } else {
            return x;
        }
    }
}

// shows the loaded stocks (4 per row) and lets the user pick one
// returns the stock number, or -1 if nothing is loaded
int pickStock() {
    if (numStocks == 0) {
        cout << "\nNo stocks loaded. Choose 1 first.\n";
        return -1;
    }
    cout << "\nLoaded stocks:\n";
    for (int i = 0; i < numStocks; i++) {
        cout << setw(3) << i + 1 << ". " << names[i];
        for (int k = names[i].length(); k < 8; k++) {
            cout << " ";
        }
        if ((i + 1) % 4 == 0) {
            cout << "\n";
        }
    }
    if (numStocks % 4 != 0) {
        cout << "\n";
    }
    return readInt("Pick a stock: ", 1, numStocks) - 1;
}


// ---------- menu options ----------

void analyzeStock() {
    int s = pickStock();
    if (s == -1) return;
    int n = numDays[s];

    cout << "\n" << names[s] << "\n";
    cout << "Days of data:  " << n << "\n";
    cout << "First price:   " << prices[s][0] << "\n";
    cout << "Last price:    " << prices[s][n - 1] << "\n";

    // UNCOMMENT when stats.h is ready:
    // computeReturns(s);
    // double vol = volatility(returns[s], n - 1);
    // cout << "Daily volatility:   " << vol * 100 << "%\n";
    // cout << "Yearly volatility:  " << vol * sqrt((double)TRADING_DAYS) * 100 << "%\n";
    // cout << "Max drawdown:       " << maxDrawdown(prices[s], n) * 100 << "%\n";
    // cout << "20 day average:     " << movingAverage(prices[s], n - 1, 20) << "\n";
    // cout << "50 day average:     " << movingAverage(prices[s], n - 1, 50) << "\n";

    cout << "(more stats will show here once stats.h is added)\n";
}

// correlation between two stocks that the user picks
void showCorrelation() {
    if (numStocks < 2) {
        cout << "\nNeed at least 2 stocks loaded.\n";
        return;
    }

    cout << "\nFirst stock:";
    int a = pickStock();
    cout << "\nSecond stock:";
    int b = pickStock();

    if (a == b) {
        cout << "\nPick two different stocks.\n";
        return;
    }

    // use the shorter of the two so the days line up
    int n = numDays[a];
    if (numDays[b] < n) n = numDays[b];
    n = n - 1;    // number of returns

    cout << "\nCorrelation of daily returns: " << names[a] << " and " << names[b] << "\n";
    cout << "Days used: " << n << "\n";

    // UNCOMMENT when stats.h is ready:
    // computeReturns(a);
    // computeReturns(b);
    // cout << "Correlation: " << correlation(returns[a], returns[b], n) << "\n";

    cout << "(correlation will show here once stats.h is added)\n";
}

void buildPortfolio() {
    if (numStocks < 2) {
        cout << "\nNeed at least 2 stocks loaded.\n";
        return;
    }
    cout << "\nPortfolio is not added yet.\n";
    // Huzaifa's portfolio functions get called from here
}

void runBacktest() {
    int s = pickStock();
    if (s == -1) return;
    cout << "\nBacktest is not added yet.\n";
    // Hassan's backtest functions get called from here
}

void riskReport() {
    int s = pickStock();
    if (s == -1) return;

    cout << "\nRisk report: " << names[s] << "\n";

    // UNCOMMENT when stats.h and risk.h are ready:
    // int n = numDays[s];
    // computeReturns(s);
    // cout << "VaR (" << CONFIDENCE * 100 << "%, 1 day):  "
    //      << valueAtRisk(returns[s], n - 1, CONFIDENCE) * 100 << "%\n";
    // cout << "Sharpe ratio:         "
    //      << sharpeRatio(returns[s], n - 1, RISK_FREE) << "\n";

    cout << "(risk numbers will show here once risk.h is added)\n";
}

void monteCarlo() {
    int s = pickStock();
    if (s == -1) return;
    cout << "\nMonte Carlo is not added yet.\n";
    // montecarlo functions get called from here
}


// ---------- menu ----------

void showMenu() {
    cout << "\n";
    cout << "QuantForge - KSE-30 trading and risk tool\n";
    cout << "Stocks loaded: " << numStocks << "\n\n";
    cout << "1. Load stock data\n";
    cout << "2. Analyze a stock\n";
    cout << "3. Correlation between two stocks\n";
    cout << "4. Build a portfolio\n";
    cout << "5. Backtest a strategy\n";
    cout << "6. Risk report\n";
    cout << "7. Monte Carlo simulation\n";
    cout << "0. Exit\n\n";
}

int main() {
    cout << fixed << setprecision(2);

    loadData();

    int choice;
    do {
        showMenu();
        choice = readInt("Choice: ", 0, 7);

        switch (choice) {
            case 1: loadData();        break;
            case 2: analyzeStock();    break;
            case 3: showCorrelation(); break;
            case 4: buildPortfolio();  break;
            case 5: runBacktest();     break;
            case 6: riskReport();      break;
            case 7: monteCarlo();      break;
            case 0: cout << "\nBye.\n"; break;
        }
    } while (choice != 0);

    return 0;
}
