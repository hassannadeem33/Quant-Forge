// QuantForge - data.h
// Loads one CSV file per stock from the data/ folder into the shared arrays
// from common.h (names, prices, numDays, numStocks).
//
// Expected CSV (oldest first OR newest first, both work):
//     Date,Open,High,Low,Close,Volume
//     2024-01-02,120.50,123.00,119.80,122.40,3500000
// Dates must look like YYYY-MM-DD.
// File names: data/OGDC.csv, data/HBL.csv ... (ticker + ".csv")

#pragma once
#include "common.h"
#include <fstream>
#include <string>
#include <cstdlib>

// ---------- settings you may need to change ----------

// Column numbers in the CSV, counting from 0.
// Date,Open,High,Low,Close,Volume  ->  date is 0, close is 4
const int DATE_COL = 0;
const int CLOSE_COL = 4;

const int NUM_TICKERS = 30;

// PLACEHOLDER LIST: replace with the real current KMI-30 tickers from PSX.
// Keep exactly 30 names. Each one needs a file data/<TICKER>.csv
const string TICKERS[NUM_TICKERS] = {
    "AIRLINK", "ATRL",  "CNERGY", "DGKC",  "EFERT",
    "ENGROH",  "FATIMA","FCCL",   "FFC",   "FFL",
    "GHNI",    "HUBC",  "LUCK",   "MARI",  "MEBL",
    "MLCF",    "MTL",   "NCPL",   "NML",   "NRL",
    "OGDC",    "PAEL",  "PIBTL",  "PPL",   "PRL",
    "PSO",     "SAZEW", "SEARL",  "SNGP",  "SYS"
};
// ---------- extra shared data made by data.h ----------

string dates[MAX_STOCKS][MAX_DAYS];   // dates[s][d] = date of prices[s][d]
string startDate = "";                // first date shared by all loaded stocks
string endDate = "";                  // last date shared by all loaded stocks


// ---------- helper: get one column out of a CSV line ----------
// col counts from 0. Handles "1,234.50" (comma inside quotes) and the
// hidden '\r' that Windows files have at the end of every line.
string getField(string line, int col) {
    string field = "";
    int current = 0;          // which column we are in right now
    bool inQuotes = false;

    for (int i = 0; i < (int)line.length(); i++) {
        char c = line[i];
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ',' && !inQuotes) {
            if (current == col) return field;   // finished our column
            current++;
            field = "";
        } else if (c != ',' && c != '\r' && c != '\n' && current == col) {
            field = field + c;
        }
    }
    if (current == col) return field;           // our column was the last one
    return "";
}


// ---------- load one stock into row s of the arrays ----------
// returns how many days were loaded (0 if the file could not be opened)
int loadOneStock(string ticker, int s) {
    string path = "data/" + ticker + ".csv";
    ifstream file(path.c_str());
    if (!file.is_open()) {
        cout << "  " << ticker << ": cannot open " << path << "\n";
        return 0;
    }

    string line;
    int count = 0;
    int lineNo = 0;

    while (getline(file, line)) {
        lineNo++;
        if (line.length() == 0) continue;

        double close = atof(getField(line, CLOSE_COL).c_str());
        if (close <= 0) {
            // the header row (line 1) lands here too, so stay quiet for it
            if (lineNo > 1) {
                cout << "  " << ticker << ": skipped bad line " << lineNo << "\n";
            }
            continue;
        }
        if (count >= MAX_DAYS) {
            cout << "  " << ticker << ": more than " << MAX_DAYS
                 << " rows, ignoring the rest\n";
            break;
        }
        dates[s][count] = getField(line, DATE_COL);
        prices[s][count] = close;
        count++;
    }
    file.close();

    // Some websites give newest first. Our rule is oldest first, so flip it.
    // (YYYY-MM-DD dates compare correctly as plain text.)
    if (count >= 2 && dates[s][0] > dates[s][count - 1]) {
        for (int i = 0; i < count / 2; i++) {
            int j = count - 1 - i;
            double tempPrice = prices[s][i];
            prices[s][i] = prices[s][j];
            prices[s][j] = tempPrice;
            string tempDate = dates[s][i];
            dates[s][i] = dates[s][j];
            dates[s][j] = tempDate;
        }
    }

    // PSX stocks cannot move more than about 7.5% a day, so a huge jump
    // usually means a bonus/split that was not adjusted. Just warn.
    for (int i = 1; i < count; i++) {
        double ratio = prices[s][i] / prices[s][i - 1];
        if (ratio > 1.25 || ratio < 0.8) {
            cout << "  " << ticker << ": big price jump on " << dates[s][i]
                 << " (check for unadjusted split/bonus)\n";
        }
    }

    return count;
}


// ---------- load everything (main.cpp calls this) ----------
// A stock is accepted only if it has the same number of days and the same
// first and last date as the first stock that loaded.
void loadData() {
    numStocks = 0;
    startDate = "";
    endDate = "";

    cout << "\nLoading stock data from the data/ folder...\n";

    for (int t = 0; t < NUM_TICKERS; t++) {
        if (numStocks >= MAX_STOCKS) break;

        int s = numStocks;                       // row we are filling
        int n = loadOneStock(TICKERS[t], s);

        if (n < 2) {
            cout << "  " << TICKERS[t] << ": not loaded (needs at least 2 prices)\n";
            continue;
        }

        if (numStocks == 0) {
            startDate = dates[s][0];             // first stock sets the reference
            endDate = dates[s][n - 1];
        } else if (n != numDays[0] || dates[s][0] != startDate
                   || dates[s][n - 1] != endDate) {
            cout << "  " << TICKERS[t] << ": REJECTED, dates do not match the "
                 << "first stock (" << n << " days, " << dates[s][0] << " to "
                 << dates[s][n - 1] << ")\n";
            continue;
        }

        names[s] = TICKERS[t];
        numDays[s] = n;
        numStocks++;
    }

    if (numStocks == 0) {
        cout << "No stocks loaded. Run from the QuantForge folder and check data/.\n";
    } else {
        cout << "Loaded " << numStocks << " stocks, " << numDays[0]
             << " days each, " << startDate << " to " << endDate << ".\n";
    }
}
