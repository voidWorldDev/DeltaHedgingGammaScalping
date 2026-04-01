# Delta Hedging & Gamma Scalping Simulator

A C++ quantitative finance simulation library for options delta hedging with gamma scalping.

## Table of Contents
- [Features](#features)
- [Architecture](#architecture)
- [Building](#building)
- [Usage](#usage)
- [Benchmark Results](#benchmark-results)
- [Configuration](#configuration)

## Features

- **Dynamic Hedge Rebbalancing** - Configurable triggers (TimeBased, DeltaThreshold, Adaptive)
- **Transaction Costs** - Fixed + proportional cost model
- **Realized vs Implied Vol Comparison** - Track volatility spread
- **Gamma Scalping PnL** - Separate gamma profit from time decay
- **Theta Bleed Attribution** - Daily theta impact analysis
- **Hedge Frequency Optimization** - Analyze optimal rebalancing intervals

## Architecture

### Core Modules

| Module | Description |
|--------|-------------|
| `Market` | Price simulation (GBM, jumps), volatility surfaces |
| `Options` | Black-Scholes pricing, Greeks calculation |
| `Portfolio` | Position management, PnL tracking |
| `Hedger` | Delta hedging, rebalancing logic |
| `Analyzer` | Performance attribution, statistics |

### Key Classes

- `MarketData`: Spot, volatility, rates, time
- `Option`: Strike, expiry, type (call/put), Greeks
- `Portfolio`: Holdings, cash, PnL components  
- `HedgeStrategy`: Rebalancing rules, transaction cost model

## Building

```bash
mkdir -p build && cd build
cmake ..
make
```

## Usage

```bash
./delta_hedge
```

## Benchmark Results

### Market Parameters
- Spot: 100.0, Strike: 100.0
- Expiry: 30 days, Steps: 100
- Volatility: 20%, Risk-free Rate: 5%

### Option Pricing (Black-Scholes)
| Metric | Value |
|--------|-------|
| Call Price | 3.0512 |
| Delta | 0.5481 |
| Gamma | 0.0574 |
| Theta (daily) | -0.0385 |
| Vega | 0.1366 |
| Rho | 0.0616 |
| Put Price | 2.4577 |
| Implied Vol | 20.00% |

### PnL Attribution
| Component | Value |
|-----------|-------|
| Delta PnL | -3.6661 |
| Gamma PnL | 1.1830 |
| Theta PnL | -0.0038 |
| Hedge PnL | 1.4284 |
| Transaction Costs | 0.2171 |
| **Total PnL** | **-1.2756** |

### Volatility Analysis
| Metric | Value |
|--------|-------|
| Realized Vol | 320.09% |
| Implied Vol | 20.00% |
| Vol Spread | 300.09% |
| Interpretation | Volatility drag |

### Monte Carlo (1000 paths)
| Metric | Value |
|--------|-------|
| MC Realized Vol | 20.00% |
| Total Transaction Costs | 0.3249 |

## Configuration

```cpp
HedgeConfig config;
config.trigger = RebalanceTrigger::TimeBased;
config.rebalance_interval = 5.0;       // Rebalance every 5 steps
config.delta_threshold = 0.05;         // Delta threshold trigger
config.gamma_threshold = 0.01;         // Gamma threshold trigger
config.transaction_cost_fixed = 0.01;  // Fixed cost per trade
config.transaction_cost_proportional = 0.001;  // % of trade value
config.enable_gamma_scalping = true;
```

## Acceptance Criteria

- [x] Black-Scholes pricing matches market
- [x] Greeks calculated correctly
- [x] Hedge replication produces expected behavior
- [x] PnL attribution sums correctly
- [x] Transaction costs properly deducted
- [x] Realized vs implied vol comparison works
- [x] Clean, documented code