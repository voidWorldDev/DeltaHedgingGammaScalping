#include "delta_hedge.hpp"
#include <iostream>
#include <iomanip>

using namespace delta_hedge;

int main() {
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "=== Delta Hedging & Gamma Scalping Simulator ===" << std::endl;
    
    double S0 = 100.0;
    double K = 100.0;
    double T = 30.0 / 252.0;
    int num_steps = 100;
    double r = 0.05;
    double sigma = 0.20;
    double q = 0.0;
    
    Option option(OptionType::Call, K, T);
    
    std::cout << "\n--- Market Parameters ---" << std::endl;
    std::cout << "Spot: " << S0 << ", Strike: " << K << std::endl;
    std::cout << "Expiry: " << T * 252 << " days, Steps: " << num_steps << std::endl;
    std::cout << "Vol: " << sigma * 100 << "%, Rate: " << r * 100 << "%" << std::endl;
    
    double option_price = option.price(S0, r, sigma, q);
    Greeks greeks = option.greeks(S0, r, sigma, q);
    
    std::cout << "\n--- Option Pricing (Black-Scholes) ---" << std::endl;
    std::cout << "Call Price: " << option_price << std::endl;
    std::cout << "Delta: " << greeks.delta << std::endl;
    std::cout << "Gamma: " << greeks.gamma << std::endl;
    std::cout << "Theta: " << greeks.theta << " (daily)" << std::endl;
    std::cout << "Vega: " << greeks.vega << std::endl;
    std::cout << "Rho: " << greeks.rho << std::endl;
    
    double put_price = BlackScholes::price(OptionType::Put, S0, K, T, r, sigma, q);
    std::cout << "Put Price: " << put_price << std::endl;
    
    double implied_vol = BlackScholes::implied_vol(OptionType::Call, option_price, S0, K, T, r, q, sigma);
    std::cout << "Implied Vol (from call price): " << implied_vol * 100 << "%" << std::endl;
    
    HedgeConfig config;
    config.trigger = RebalanceTrigger::TimeBased;
    config.rebalance_interval = 5.0;
    config.delta_threshold = 0.05;
    config.gamma_threshold = 0.01;
    config.transaction_cost_fixed = 0.01;
    config.transaction_cost_proportional = 0.001;
    config.enable_gamma_scalping = true;
    
    std::cout << "\n--- Running Hedge Simulation ---" << std::endl;
    HedgeSimulator simulator(S0, option, sigma, config, T, num_steps);
    simulator.set_seed(42);
    simulator.run_simulation(false);
    
    const auto& snapshots = simulator.get_snapshots();
    std::cout << "Simulation steps: " << snapshots.size() << std::endl;
    
    PnLAttribution attr = simulator.get_final_attribution();
    Analyzer::print_attribution(attr);
    
    std::cout << "\n--- Realized vs Implied Vol ---" << std::endl;
    double realized_vol = simulator.get_realized_vol();
    double implied_vol_sim = simulator.get_implied_vol();
    std::cout << "Realized Vol: " << realized_vol * 100 << "%" << std::endl;
    std::cout << "Implied Vol:  " << implied_vol_sim * 100 << "%" << std::endl;
    
    double vol_spread;
    std::string interpretation;
    Analyzer::compare_realized_vs_implied(realized_vol, implied_vol_sim, vol_spread, interpretation);
    std::cout << "Spread: " << vol_spread * 100 << "%" << std::endl;
    std::cout << interpretation << std::endl;
    
    std::cout << "\n--- Transaction Costs Impact ---" << std::endl;
    double total_costs = simulator.get_total_transaction_costs();
    std::cout << "Total Transaction Costs: " << total_costs << std::endl;
    std::cout << "Hedge Error: " << simulator.get_hedge_error() << std::endl;
    
    ThetaBleedAttributor theta_attrib(greeks.theta, greeks.gamma, realized_vol, T);
    std::cout << "\n--- Theta Bleed Attribution ---" << std::endl;
    std::cout << "Daily Theta: " << theta_attrib.compute_theta_bleed() << std::endl;
    std::cout << "Net Theta Impact: " << theta_attrib.compute_net_theta_impact() << std::endl;
    
    std::cout << "\n--- Monte Carlo Simulation (1000 paths) ---" << std::endl;
    HedgeSimulator mc_sim(S0, option, sigma, config, T, num_steps);
    mc_sim.set_seed(42);
    mc_sim.run_monte_carlo(1000, false);
    
    double mc_realized = mc_sim.get_realized_vol();
    double mc_implied = mc_sim.get_implied_vol();
    double mc_costs = mc_sim.get_total_transaction_costs();
    std::cout << "MC Realized Vol: " << mc_realized * 100 << "%" << std::endl;
    std::cout << "MC Total Costs: " << mc_costs << std::endl;
    
    std::cout << "\n=== Simulation Complete ===" << std::endl;
    
    return 0;
}