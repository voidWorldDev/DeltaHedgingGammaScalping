#ifndef HEDGER_HPP
#define HEDGER_HPP

#include "options.hpp"
#include "portfolio.hpp"
#include "market.hpp"
#include <memory>
#include <functional>

namespace delta_hedge {

enum class RebalanceTrigger {
    TimeBased,
    DeltaThreshold,
    GammaThreshold,
    Adaptive
};

struct HedgeConfig {
    RebalanceTrigger trigger;
    double rebalance_interval;
    double delta_threshold;
    double gamma_threshold;
    double transaction_cost_fixed;
    double transaction_cost_proportional;
    bool enable_gamma_scalping;
};

class HedgeStrategy {
public:
    HedgeStrategy(const HedgeConfig& config);
    
    bool should_rebalance(double time, double spot, double current_delta,
                          double prev_delta, double gamma);
    
    double calculate_transaction_cost(double trade_value);
    double get_delta_threshold() const;
    double get_gamma_threshold() const;
    bool is_gamma_scalping_enabled() const;

private:
    HedgeConfig config_;
    double time_since_last_rebalance_;
};

class DeltaHedger {
public:
    DeltaHedger(const HedgeConfig& config, const Option& option);
    
    void set_market_data(double spot, double risk_free_rate, double dividend_yield);
    void set_volatility(double sigma);
    
    void rebalance(double time, double spot, double option_price, 
                   const Greeks& greeks, double transaction_costs);
    
    long get_position() const;
    double get_hedge_pnl() const;
    double get_cumulative_pnl() const;
    
    const Portfolio& get_portfolio() const;
    const HedgeStrategy& get_strategy() const;
    
    void update_hedge_pnl(double pnl);
    void add_transaction_cost(double cost);

private:
    HedgeConfig config_;
    const Option& option_;
    Portfolio portfolio_;
    HedgeStrategy strategy_;
    double hedge_pnl_;
    double cumulative_hedge_pnl_;
    double total_transaction_costs_;
    double implied_vol_;
    double risk_free_rate_;
    double dividend_yield_;
};

class HedgeSimulator {
public:
    HedgeSimulator(double S0, const Option& option, double sigma,
                   const HedgeConfig& config, double T, int num_steps);
    
    void run_simulation(bool verbose = false);
    void run_monte_carlo(int num_paths, bool verbose = false);
    
    const std::vector<HedgeSnapshot>& get_snapshots() const;
    PnLAttribution get_final_attribution() const;
    double get_realized_vol() const;
    double get_implied_vol() const;
    double get_total_transaction_costs() const;
    double get_hedge_error() const;
    
    void set_seed(unsigned int seed);

private:
    void initialize();
    void step(double dt, double new_spot);
    void compute_attribution();
    
    double S0_;
    const Option& option_;
    double implied_vol_;
    HedgeConfig config_;
    double T_;
    int num_steps_;
    MarketSimulator market_;
    
    std::vector<HedgeSnapshot> snapshots_;
    PnLAttribution final_attribution_;
    double realized_vol_;
    double total_transaction_costs_;
    double hedge_error_;
    
    std::vector<double> price_path_;
    std::vector<double> hedge_positions_;
    double cumulative_hedge_pnl_;
};

}

#endif