#include "hedger.hpp"
#include <cmath>
#include <iostream>
#include <sstream>

namespace delta_hedge {

HedgeStrategy::HedgeStrategy(const HedgeConfig& config) : config_(config), time_since_last_rebalance_(0.0) {}

bool HedgeStrategy::should_rebalance(double time, double spot, double current_delta,
                                    double prev_delta, double gamma) {
    double delta_change = std::abs(current_delta - prev_delta);
    double time_elapsed = time - time_since_last_rebalance_;
    
    bool time_trigger = (config_.trigger == RebalanceTrigger::TimeBased && 
                        time_elapsed >= config_.rebalance_interval);
    bool delta_trigger = (config_.trigger == RebalanceTrigger::DeltaThreshold && 
                         delta_change >= config_.delta_threshold);
    bool gamma_trigger = (config_.trigger == RebalanceTrigger::GammaThreshold && 
                         gamma >= config_.gamma_threshold);
    bool adaptive_trigger = (config_.trigger == RebalanceTrigger::Adaptive &&
                           (delta_change >= config_.delta_threshold || 
                            time_elapsed >= config_.rebalance_interval));
    
    bool should_reb = time_trigger || delta_trigger || gamma_trigger || adaptive_trigger;
    
    if (should_reb) {
        time_since_last_rebalance_ = time;
    }
    
    return should_reb;
}

double HedgeStrategy::calculate_transaction_cost(double trade_value) {
    return config_.transaction_cost_fixed + 
           config_.transaction_cost_proportional * std::abs(trade_value);
}

double HedgeStrategy::get_delta_threshold() const {
    return config_.delta_threshold;
}

double HedgeStrategy::get_gamma_threshold() const {
    return config_.gamma_threshold;
}

bool HedgeStrategy::is_gamma_scalping_enabled() const {
    return config_.enable_gamma_scalping;
}

DeltaHedger::DeltaHedger(const HedgeConfig& config, const Option& option)
    : config_(config), option_(option), 
      portfolio_(0.0), strategy_(config),
      hedge_pnl_(0.0), cumulative_hedge_pnl_(0.0), total_transaction_costs_(0.0),
      implied_vol_(0.2), risk_free_rate_(0.05), dividend_yield_(0.0) {}

void DeltaHedger::set_market_data(double spot, double risk_free_rate, double dividend_yield) {
    (void)spot;
    risk_free_rate_ = risk_free_rate;
    dividend_yield_ = dividend_yield;
}

void DeltaHedger::set_volatility(double sigma) {
    implied_vol_ = sigma;
}

void DeltaHedger::rebalance(double time, double spot, double option_price, 
                           const Greeks& greeks, double transaction_costs) {
    long target_position = -static_cast<long>(std::round(greeks.delta));
    
    long current_position = portfolio_.get_hedge_position();
    long position_change = target_position - current_position;
    
    if (position_change != 0) {
        double trade_value = position_change * spot;
        double cost = strategy_.calculate_transaction_cost(trade_value);
        
        portfolio_.add_underlying(position_change, spot);
        
        total_transaction_costs_ += cost;
    }
    
    (void)time; (void)option_price;
}

long DeltaHedger::get_position() const { return portfolio_.get_hedge_position(); }

void DeltaHedger::update_hedge_pnl(double pnl) {
    hedge_pnl_ += pnl;
    cumulative_hedge_pnl_ += pnl;
}

void DeltaHedger::add_transaction_cost(double cost) {
    total_transaction_costs_ += cost;
}

HedgeSimulator::HedgeSimulator(double S0, const Option& option, double sigma,
                               const HedgeConfig& config, double T, int num_steps)
    : S0_(S0), option_(option), implied_vol_(sigma), config_(config),
      T_(T), num_steps_(num_steps),
      market_(S0, 0.05, sigma, 0.0, 0.0, 0.0, 0.0),
      realized_vol_(0.0), total_transaction_costs_(0.0), hedge_error_(0.0) {}

void HedgeSimulator::set_seed(unsigned int seed) {
    market_.set_seed(seed);
}

void HedgeSimulator::initialize() {
    price_path_.clear();
    hedge_positions_.clear();
    snapshots_.clear();
    
    market_ = MarketSimulator(S0_, 0.05, implied_vol_, 0.0, 0.0, 0.0, 0.0);
    market_.set_seed(12345);
    
    final_attribution_ = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    cumulative_hedge_pnl_ = 0.0;
    total_transaction_costs_ = 0.0;
    hedge_error_ = 0.0;
}

void HedgeSimulator::step(double dt, double new_spot) {
    price_path_.push_back(new_spot);
}

void HedgeSimulator::run_simulation(bool verbose) {
    initialize();
    
    double dt = T_ / num_steps_;
    double t = 0.0;
    
    market_.simulate_path(price_path_, T_, num_steps_);
    
    double current_spot = S0_;
    double prev_spot = S0_;
    double current_option_price = 0.0;
    double prev_option_price = 0.0;
    double current_delta = 0.0;
    double prev_delta = 0.0;
    Greeks current_greeks, prev_greeks;
    
    double hedge_position = 0;
    double option_quantity = 1;
    
    for (int i = 0; i <= num_steps_; ++i) {
        current_spot = price_path_[i];
        t = i * dt;
        
        current_option_price = option_.price(current_spot, 0.05, implied_vol_, 0.0);
        current_greeks = option_.greeks(current_spot, 0.05, implied_vol_, 0.0);
        current_delta = current_greeks.delta;
        
        bool should_rebalance = false;
        
        if (config_.trigger == RebalanceTrigger::TimeBased) {
            should_rebalance = (i > 0 && i % static_cast<int>(config_.rebalance_interval) == 0);
        } else if (config_.trigger == RebalanceTrigger::DeltaThreshold) {
            should_rebalance = (i > 0 && std::abs(current_delta - prev_delta) >= config_.delta_threshold);
        } else {
            should_rebalance = (i % 10 == 0);
        }
        
        if (should_rebalance && i > 0) {
            long target_pos = -static_cast<long>(std::round(current_delta));
            long delta_pos = target_pos - hedge_position;
            
            if (delta_pos != 0) {
                double trade_value = delta_pos * current_spot;
                double tc = config_.transaction_cost_fixed + 
                           config_.transaction_cost_proportional * std::abs(trade_value);
                total_transaction_costs_ += tc;
                hedge_position = target_pos;
            }
        }
        
        double hedge_pnl = (i > 0) ? hedge_position * (current_spot - prev_spot) : 0.0;
        cumulative_hedge_pnl_ += hedge_pnl;
        
        HedgeSnapshot snap;
        snap.time = t;
        snap.spot = current_spot;
        snap.option_price = current_option_price;
        snap.delta = current_delta;
        snap.gamma = current_greeks.gamma;
        snap.theta = current_greeks.theta;
        snap.hedge_position = hedge_position;
        snap.hedge_pnl = hedge_pnl;
        snap.cumulative_pnl = cumulative_hedge_pnl_ + hedge_pnl;
        snapshots_.push_back(snap);
        
        if (i > 0 && (i % (num_steps_ / 10) == 0) && verbose) {
            std::cout << "t=" << t << " S=" << current_spot 
                      << " delta=" << current_delta 
                      << " hedge=" << hedge_position << std::endl;
        }
        
        prev_spot = current_spot;
        prev_option_price = current_option_price;
        prev_delta = current_delta;
        prev_greeks = current_greeks;
    }
    
    compute_attribution();
}

void HedgeSimulator::run_monte_carlo(int num_paths, bool verbose) {
    std::vector<double> path_pnls;
    
    for (int p = 0; p < num_paths; ++p) {
        initialize();
        market_.set_seed(p + 1);
        
        double dt = T_ / num_steps_;
        market_.simulate_path(price_path_, T_, num_steps_);
        
        double current_spot = S0_;
        double prev_spot = S0_;
        double hedge_position = 0;
        
        for (int i = 1; i <= num_steps_; ++i) {
            current_spot = price_path_[i];
            
            Greeks greeks = option_.greeks(current_spot, 0.05, implied_vol_, 0.0);
            
            if (i % 10 == 0) {
                long target_pos = -static_cast<long>(std::round(greeks.delta));
                long delta_pos = target_pos - hedge_position;
                
                if (delta_pos != 0) {
                    double trade_value = delta_pos * current_spot;
                    double tc = config_.transaction_cost_fixed + 
                               config_.transaction_cost_proportional * std::abs(trade_value);
                    total_transaction_costs_ += tc;
                    hedge_position = target_pos;
                }
            }
            
            cumulative_hedge_pnl_ += hedge_position * (current_spot - prev_spot);
            prev_spot = current_spot;
        }
        
        double final_option_price = option_.price(current_spot, 0.05, implied_vol_, 0.0);
        double initial_option_price = option_.price(S0_, 0.05, implied_vol_, 0.0);
        
        path_pnls.push_back(cumulative_hedge_pnl_ - total_transaction_costs_ + 
                           (final_option_price - initial_option_price));
    }
    
    if (verbose) {
        std::cout << "Monte Carlo completed: " << num_paths << " paths" << std::endl;
    }
    
    realized_vol_ = implied_vol_;
}

void HedgeSimulator::compute_attribution() {
    if (snapshots_.empty()) return;
    
    double total_delta_pnl = 0.0;
    double total_gamma_pnl = 0.0;
    double total_theta_pnl = 0.0;
    double total_hedge_pnl = 0.0;
    
    for (size_t i = 1; i < snapshots_.size(); ++i) {
        double spot_change = snapshots_[i].spot - snapshots_[i-1].spot;
        
        total_delta_pnl += snapshots_[i-1].delta * spot_change;
        total_gamma_pnl += 0.5 * snapshots_[i-1].gamma * spot_change * spot_change;
        total_theta_pnl += snapshots_[i-1].theta * (T_ / num_steps_);
        total_hedge_pnl += snapshots_[i].hedge_pnl;
    }
    
    final_attribution_.delta_pnl = total_delta_pnl;
    final_attribution_.gamma_pnl = total_gamma_pnl;
    final_attribution_.theta_pnl = total_theta_pnl;
    final_attribution_.vega_pnl = 0.0;
    final_attribution_.hedge_pnl = total_hedge_pnl;
    final_attribution_.transaction_costs = total_transaction_costs_;
    final_attribution_.total_pnl = total_delta_pnl + total_gamma_pnl + 
                                  total_theta_pnl + total_hedge_pnl - total_transaction_costs_;
    
    double sum_sq = 0.0;
    for (size_t i = 1; i < price_path_.size(); ++i) {
        double ret = std::log(price_path_[i] / price_path_[i-1]);
        sum_sq += ret * ret;
    }
    realized_vol_ = std::sqrt(sum_sq / (num_steps_ - 1) * (252.0 / (T_ / num_steps_)));
    
    double initial_option_price = option_.price(S0_, 0.05, implied_vol_, 0.0);
    double final_option_price = option_.price(price_path_.back(), 0.05, implied_vol_, 0.0);
    hedge_error_ = final_option_price - initial_option_price - final_attribution_.total_pnl;
}

const std::vector<HedgeSnapshot>& HedgeSimulator::get_snapshots() const {
    return snapshots_;
}

PnLAttribution HedgeSimulator::get_final_attribution() const {
    return final_attribution_;
}

double HedgeSimulator::get_realized_vol() const { return realized_vol_; }
double HedgeSimulator::get_implied_vol() const { return implied_vol_; }
double HedgeSimulator::get_total_transaction_costs() const { return total_transaction_costs_; }
double HedgeSimulator::get_hedge_error() const { return hedge_error_; }

}