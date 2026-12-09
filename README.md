# QuantForge

Our CS-110 semester project at NUST SEECS. It's a C++ program that runs in the terminal and lets you test trading ideas on PSX stock data (the KMI-30).

Team Sprocketeers: Hassan Nadeem (team lead), M. Abdullah, M Huzaifa Asim

## What is this

Most stock tools tell you "this strategy made 34%" and that's it. You don't see how they got that number, and they usually ignore trading costs, how much risk you took, and whether the strategy was secretly using future prices.

We wanted to build one where you can read all the code behind every number. No GUI, no Python, no finance libraries, just C++ and the math written by us.

## What it can do

- Stock stats: returns, volatility, drawdown, moving averages
- Correlation between stocks
- Backtest 4 strategies with trading costs, compared to just holding
- Risk numbers: VaR, CVaR, Sharpe, Sortino, beta
- Split money across stocks (equal weights, min risk, best Sharpe) - in progress
- Monte Carlo simulation of future prices - in progress

## Status

- [x] Data cleaning and loading (30 stocks + index, 733 days)
- [x] Stock stats (`stats.h`)
- [x] Risk numbers (`risk.h`)
- [x] Backtesting (`backtest.h`)
- [ ] Portfolio weights (`portfolio.h`)
- [ ] Monte Carlo (`montecarlo.h`)
- [ ] Checking all results against Excel
- [ ] Error handling pass

## Running it

```
git clone https://github.com/<username>/QuantForge.git
cd QuantForge
g++ -std=c++17 -Wall main.cpp -o quantforge
./quantforge
```

On Windows run `quantforge.exe`. Run it from the QuantForge folder, otherwise it can't find the data files.

## Data

Each stock is a CSV file in `data/` named TICKER.csv with the columns
Date,Open,High,Low,Close,Volume, oldest first. There are 30 KMI-30 stocks,
733 trading days each, from 2023-12-08 to 2026-12-04, with identical dates.
data.h reads only the Date and Close columns.

`data/KMI30.csv` is the KMI 30 index on the same dates and with the same
columns. It is not a stock and is not loaded by data.h.

Sources: 28 stocks come from Yahoo Finance. ENGROH, HUBC and the KMI 30
index come from Investing.com because Yahoo does not carry them. These are
not official PSX numbers.

Cleaning: obviously wrong Yahoo rows were removed. Earlier prices were
rescaled for splits or bonus issues that the data source did not adjust
(MARI, LUCK, SYS, MTL). 19 days on which PSX was closed (zero volume in
every stock) were removed. Yahoo prices are adjusted for splits and
dividends, so old prices are lower than the quotes of the time. Returns
are correct.

## Code

Everything is in header files and you only compile `main.cpp`.

- `common.h` has the shared arrays and constants
- `data.h` loads the files
- `stats.h`, `risk.h`, `backtest.h` are one feature each
- `portfolio.h` and `montecarlo.h` are still being written

We only used what we've learned in class (arrays, loops, functions and `<cmath>`), plus basic file reading.

## Checking it works

We are comparing volatility, correlation and VaR with Excel, and testing the backtester on cases where we already know the answer, like buy-and-hold with zero costs, and flat prices where nothing should trade.

## Be careful

This is a student project. Past prices don't predict the future, our models are simple, and we only use 30 stocks and about three years of data, so results show how the tools work, not what will happen. The data is not official PSX data. Don't trade real money based on it.
