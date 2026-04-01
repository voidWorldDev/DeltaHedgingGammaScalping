# Delta Hedging & Gamma Scalping Simulator

## Project Overview
- **Type**: Quantitative finance simulation library
- **Core functionality**: Simulate options delta hedging with gamma scalping, analyze PnL attribution
- **Target users**: Quant developers, traders, finance students

## Architecture

### Core Modules
1. `Market` - Price simulation (GBM, jumps), volatility surfaces
2. `Options` - Greeks calculation (Black-Scholes), pricing
3. `Portfolio` - Position management, PnL tracking
4. `Hedger` - Dynamic delta hedging, rebalancing logic
5. `Analyzer` - Performance attribution, statistics

### Key Classes
- `MarketData`: Spot, volatility, rates, time
- `Option`: Strike, expiry, type (call/put), Greeks
- `Portfolio`: Holdings, cash, PnL components
- `HedgeStrategy`: Rebalancing rules, transaction cost model

## Functionality Specification

### 1. Market Simulation
- Geometric Brownian Motion with configurable drift/vol
- Jump-diffusion (Merton model) optional
- Term structure for volatility

### 2. Options Pricing
- Black-Scholes closed-form
- Greeks: Delta, Gamma, Theta, Vega, Rho
- Implied volatility calculation

### 3. Delta Hedging
- Continuous rebalancing simulation
- Discrete rebalancing with configurable frequency
- Transaction cost model (fixed + proportional)
- Hedge error tracking

### 4. Gamma Scalping
- Gamma PnL vs time decay separation
- Scalping profit/loss calculation
- Optimal hedge frequency analysis

### 5. Attribution Analysis
- Delta PnL
- Gamma PnL  
- Theta (time decay) PnL
- Vega PnL
- Transaction cost impact
- Realized vs implied vol comparison

## Configuration
- Risk-free rate
- Transaction cost parameters
- Rebalancing frequency
- Simulation paths

## Acceptance Criteria
- [ ] Black-Scholes pricing matches market
- [ ] Greeks calculated correctly
- [ ] Hedge replication produces expected behavior
- [ ] PnL attribution sums correctly
- [ ] Transaction costs properly deducted
- [ ] Realized vs implied vol comparison works
- [ ] Clean, documented code