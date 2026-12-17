# MarketMicro — Limit Order Book Simulator

A command-line trading-market simulator written in C. It maintains a simple limit order book, matches incoming buy and sell orders, and records simulated trades.

## Features

- Submit limit BUY and SELL orders.
- Match crossing orders using price-time priority.
- Partially fill orders and retain unfilled quantities in the book.
- Cancel outstanding orders.
- Display the order book and trade history.
- Read commands interactively or from a text file.

## Concepts demonstrated

C structs, enums, arrays, pointers, functions, string parsing, file I/O, state management, and algorithmic selection/sorting logic.

## Build

```bash
gcc -std=c11 -Wall -Wextra -o marketmicro src/main.c
```

## Run

Interactive mode:

```bash
./marketmicro
```

Run the included example:

```bash
./marketmicro examples/demo.txt
```

## Commands

```text
BUY 100.25 10
SELL 100.30 5
CANCEL 2
BOOK
TRADES
HELP
QUIT
```

Prices are entered in dollars with two decimal places; quantities are whole units.

## Matching rules

- A BUY order can match the lowest available SELL price at or below its limit.
- A SELL order can match the highest available BUY price at or above its limit.
- Better prices execute first; orders at the same price are prioritised by arrival sequence.
- Trades execute at the resting order's price.

## Scope

This is an educational, single-threaded simulator with fixed in-memory capacity. It does not connect to an exchange, use live market data, model fees or latency, or provide investment functionality.
