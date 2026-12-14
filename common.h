//Shared constants and data arrays SAME FOR EVERYONE 
//  Do not rename or resize anything here without telling the group.

//RULES PLS CHECK BEFORE MAKING UR OWN MODULE FILES
//1.Returns are decimals: 0.05 means 5%
//2.All calculations use DAILY numbers. Convert to yearly only when printing.
//3.Prices go oldest first, newest last
//4.Confidence is 0.95, not 95
//5.Stock number s refers to the same stock in every array
//6.Every function that takes an array also takes its length n
//7.A stock with n prices has n - 1 returns


#pragma once
#include <iostream>
#include <string>
using namespace std;

//constants 
const int MAX_STOCKS = 32;          //KSE-30 stocks (30) + the index + 1 spare
const int MAX_DAYS = 800;            //most days of prices per EACH stock

const int TRADING_DAYS = 252;        //trading days in one year (for annualizing)
const double RISK_FREE = 0.12;       //yearly risk-free rate, 0.12 = 12% (PLACEHOLDER: update to the current rate)
const double CONFIDENCE = 0.95;      //default confidence level for VaR

const double TRADE_COST = 0.0015;    //0.15% cost on every trade
const double SLIPPAGE = 0.0005;      //0.05% slippage on every trade

//SHARED DATA FOR ALL
// prices[s][d]=price of stock s on day d
// returns[s][d]=return of stock s between day d and day d+1
string names[MAX_STOCKS];                // names[0] = "HBL", names[1] = "OGDC" ...
double prices[MAX_STOCKS][MAX_DAYS];     // the price table
double returns[MAX_STOCKS][MAX_DAYS];    // the returns table
int numDays[MAX_STOCKS];                 // how many prices each stock really has
int numStocks = 0;                       // how many stocks are loaded right now
