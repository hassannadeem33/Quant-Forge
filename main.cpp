// Data loading is in data.h. 
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
#include "common.h"
#include "data.h"    
#include "stats.h" 
#include "risk.h"        
#include "portfolio.h"     
#include "backtest.h"     
#include "montecarlo.h"    

using namespace std;
//input helpers
// asks until the user types a whole number between low and high
int readInt(string prompt, int low, int high) {
    int x;
    while (true) {
        cout << prompt;
        cin >> x;
        if (cin.eof()) exit(0);
        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Please type a number.\n";
            continue;
        }
        cin.ignore(1000, '\n');
        if (x < low || x >high) {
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
//menu options
void analyzeStock() {
    int s = pickStock();
    if (s == -1) return;
    int n = numDays[s];

    if (n < 60) {
        cout << "\nNot enough data for this stock (need at least 60 days).\n";
        return;
    }

    cout << "\n" << names[s] << "\n";
    cout << "Days of data: " << n << "\n";
    cout << "First price: " << prices[s][0] << "\n";
    cout << "Last price:  " << prices[s][n - 1] << "\n";
//stats file module 
    calcReturns(prices[s], n, returns[s]);
    double vol = calcStdDev(returns[s], n - 1);
    cout << "Daily volatility: " << vol * 100 << "%\n";
    cout << "Yearly volatility: " << vol * sqrt((double)TRADING_DAYS) * 100 << "%\n";
    int peakDay, troughDay;
    cout << "Max drawdown: " << calcMaxDrawdown(prices[s], n, peakDay, troughDay) * 100 << "%\n";
    cout << "20 day average: " << latestMovingAverage(prices[s], n, 20) << "\n";
    cout << "50 day average: " << latestMovingAverage(prices[s], n, 50) << "\n";
}

// correlation between two stocks that the user picks
// shows how closely their daily returns move together (-1 to +1)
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

    if (n < 60) {
        cout << "\nNot enough data to compare these stocks (need at least 60 days).\n";
        return;
    }

    calcReturns(prices[a], numDays[a], returns[a]);
    calcReturns(prices[b], numDays[b], returns[b]);

    // start offsets so both use their most recent n returns
    int startA = numDays[a] - 1 - n;
    int startB = numDays[b] - 1 - n;

    cout << "\nCorrelation of daily returns: " << names[a] << " and " << names[b] << "\n";
    cout << "Days used: " << n << "\n";
    cout << "Correlation: "
         << calcCorrelation(returns[a] + startA, returns[b] + startB, n) << "\n";

}

void buildPortfolio() {
    if (numStocks < 2) {
        cout << "\nNeed at least 2 stocks loaded.\n";
        return;
    }
    cout << "\nPortfolio is not added yet.\n";
    // portfolio functions get called from here
}

void runBacktest() {
    int s = pickStock();
    if (s == -1) return;
    // backtest functions get called from here
    runBacktestMenu(s);
}

void riskReport() {
    int s = pickStock();
    if (s == -1) return;

    cout << "\nRisk report: " << names[s] << "\n";

    
    int n = numDays[s];
    if (n < 60) {
        cout << "Not enough data for this stock (need at least 60 days).\n";
        return;
    }
    calcReturns(prices[s], n, returns[s]);
    cout << "VaR (" << CONFIDENCE * 100 << "%, 1 day):  "
    << historicalVaR(returns[s], n - 1, CONFIDENCE) * 100 << "%\n";
    cout << "Sharpe ratio:         "
          << sharpeRatio(returns[s], n - 1, RISK_FREE) << "\n";

}

void monteCarlo() {
    int s = pickStock();
    int days = readInt("Days to simulate (1-252): ", 1, 252);
    int paths = readInt("Number of paths (100-20000): ", 100, 20000);
    int driftMode = readInt("Drift (1 = past average, 2 = risk-free): ", 1, 2);
    monteCarloReport(s, days, paths, driftMode);
}

// menu

void showMenu() {
    cout << "\n";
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

    cout << "\n";
    cout << "Welcome to QuantForge\n";
    cout << "KMI-30 trading and risk tool\n";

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
