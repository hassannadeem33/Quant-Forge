# QuantForge

Our CS-110 semester project at NUST SEECS. It's a C++ program that runs in the terminal and lets you test trading ideas on PSX stock data.

Team Sprocketeers: Hassan Nadeem (TEAM LEAD), M. Abdullah, M Huzaifa Asim

## What is this

Most stock tools tell you "this strategy made 34%" and that's it. You don't see how they got that number, and they usually ignore trading costs, how much risk you took, and whether the strategy was secretly using future prices.

We wanted to build one where you can read all the code behind every number. No GUI, no Python, no finance libraries, just C++ and the math written by us.

## What it can do

- Stock stats: returns, volatility, drawdown, moving averages
- Correlation between stocks
- Split money across stocks (equal weights, min risk, best Sharpe)
- Backtest 4 strategies with trading costs, compared to just holding
- Risk numbers: VaR, CVaR, Sharpe, Sortino, beta
- Monte Carlo simulation of future prices

## Running it

```
git clone https://github.com/<username>/QuantForge.git
cd QuantForge
g++ -std=c++17 main.cpp -o quantforge
./quantforge
```

Run it from the QuantForge folder, otherwise it can't find the data files.

## Data

Each stock is a CSV file in `data/` named TICKER.csv with the columns
Date,Open,High,Low,Close,Volume, oldest first. There are 28 KMI-30 stocks,
752 trading days each, from 2023-12-08 to 2026-12-04, with identical dates.
data.h reads only the Date and Close columns.

Source: Yahoo Finance, downloaded once. Cleaned by removing glitch rows
and by adjusting earlier prices for splits and bonus issues that Yahoo did
not adjust (MARI, LUCK, SYS, MTL). Prices before a split are therefore
smaller adjusted numbers. ENGROH and HUBC were not available.

## Code

Everything is in header files and you only compile `main.cpp`.

- `common.h` has the shared arrays and constants
- `data.h` loads the files
- `stats.h`, `risk.h`, `portfolio.h`, `backtest.h`, `montecarlo.h` are one feature each

We only used what we've learned in class: arrays, loops, functions and `<cmath>`.

## Checking it works

We compared volatility, correlation and VaR with Excel, and tested the backtester with cases where we already knew the answer (like buy-and-hold with zero costs).

## Be careful

This is a student project. Past prices don't predict the future, our models are simple, and we only used a few stocks. Don't trade real money based on it.
