#include "analyzer.hpp"
#include "portfolio.hpp"
#include <cmath>
#include <iostream>
#include <sstream>
#include <algorithm>

namespace delta_hedge {

Analyzer::Analyzer() {}

void Analyzer::add_result(double pnl, double transaction_costs, double hedge_error,
                          double realized_vol, double implied_vol) {
    pnls_.push_back(pnl);
    costs_.push_back(transaction_costs);
    hedge_errors_.push_back(hedge_error);
    realized_vols_.push_back(realized_vol);
    implied_vols_.push_back(implied_vol);
}

SimulationStats Analyzer::compute_statistics() const {
    SimulationStats stats;
    
    if (pnls_.empty()) {
        return stats;
    }
    
    double sum = 0.0;
    double sum_sq = 0.0;
    double positive_count = 0.0;
    double negative_count = 0.0;
    double sum_positive = 0.0;
    double sum_negative = 0.0;
    double max_dd = 0.0;
    double running_pnl = 0.0;
    double running_max = -1e10;
    
    for (size_t i = 0; i < pnls_.size(); ++i) {
        double pnl = pnls_[i];
        sum += pnl;
        sum_sq += pnl * pnl;
        
        if (pnl > 0) {
            positive_count++;
            sum_positive += pnl;
        } else {
            negative_count++;
            sum_negative += pnl;
        }
        
        running_pnl += pnl;
        running_max = std::max(running_max, running_pnl);
        max_dd = std::max(max_dd, running_max - running_pnl);
    }
    
    stats.mean_pnl = sum / pnls_.size();
    stats.std_pnl = std::sqrt(sum_sq / pnls_.size() - stats.mean_pnl * stats.mean_pnl);
    stats.sharpe_ratio = (stats.std_pnl > 0) ? stats.mean_pnl / stats.std_pnl * std::sqrt(252.0) : 0.0;
    stats.max_drawdown = max_dd;
    stats.win_rate = positive_count / pnls_.size();
    stats.avg_win = (positive_count > 0) ? sum_positive / positive_count : 0.0;
    stats.avg_loss = (negative_count > 0) ? sum_negative / negative_count : 0.0;
    
    double total_costs = 0.0;
    for (auto c : costs_) total_costs += c;
    stats.total_transaction_costs = total_costs;
    
    double total_realized = 0.0;
    double total_implied = 0.0;
    for (size_t i = 0; i < realized_vols_.size(); ++i) {
        total_realized += realized_vols_[i];
        total_implied += implied_vols_[i];
    }
    stats.realized_vol = total_realized / realized_vols_.size();
    stats.implied_vol = total_implied / implied_vols_.size();
    stats.vol_spread = stats.realized_vol - stats.implied_vol;
    
    double total_errors = 0.0;
    double max_error = 0.0;
    for (auto e : hedge_errors_) {
        total_errors += std::abs(e);
        max_error = std::max(max_error, std::abs(e));
    }
    stats.avg_hedge_error = total_errors / hedge_errors_.size();
    stats.max_hedge_error = max_error;
    
    return stats;
}

HedgeFrequencyAnalysis Analyzer::analyze_optimal_frequency(
    const std::vector<double>& pnl_by_frequency,
    const std::vector<double>& frequencies) {
    
    HedgeFrequencyAnalysis result;
    
    if (pnl_by_frequency.empty() || frequencies.empty()) {
        return result;
    }
    
    size_t best_idx = 0;
    double best_pnl = -1e10;
    
    for (size_t i = 0; i < pnl_by_frequency.size(); ++i) {
        if (pnl_by_frequency[i] > best_pnl) {
            best_pnl = pnl_by_frequency[i];
            best_idx = i;
        }
    }
    
    result.optimal_frequency = frequencies[best_idx];
    result.pnl_per_trade = (pnl_by_frequency[best_idx] > 0) ? 
        pnl_by_frequency[best_idx] : 0.0;
    result.total_trades = pnl_by_frequency[best_idx] * 100;
    result.frequency_sensitivity = 0.0;
    
    return result;
}

void Analyzer::compare_realized_vs_implied(double realized_vol, double implied_vol,
                                          double& spread, std::string& interpretation) {
    spread = realized_vol - implied_vol;
    
    std::ostringstream oss;
    if (std::abs(spread) < 0.02) {
        oss << "Realized vol (" << realized_vol << ") close to implied (" << implied_vol << ")";
    } else if (spread > 0) {
        oss << "Realized vol (" << realized_vol << ") higher than implied (" << implied_vol << ") - volatility drag";
    } else {
        oss << "Realized vol (" << realized_vol << ") lower than implied (" << implied_vol << ") - volatility pickup";
    }
    interpretation = oss.str();
}

void Analyzer::print_summary(const SimulationStats& stats) {
    std::cout << "\n=== Simulation Summary ===" << std::endl;
    std::cout << "Mean PnL:        " << stats.mean_pnl << std::endl;
    std::cout << "Std Dev PnL:     " << stats.std_pnl << std::endl;
    std::cout << "Sharpe Ratio:    " << stats.sharpe_ratio << std::endl;
    std::cout << "Max Drawdown:    " << stats.max_drawdown << std::endl;
    std::cout << "Win Rate:        " << stats.win_rate * 100 << "%" << std::endl;
    std::cout << "Avg Win:         " << stats.avg_win << std::endl;
    std::cout << "Avg Loss:        " << stats.avg_loss << std::endl;
    std::cout << "Total Costs:     " << stats.total_transaction_costs << std::endl;
    std::cout << "Realized Vol:    " << stats.realized_vol << std::endl;
    std::cout << "Implied Vol:     " << stats.implied_vol << std::endl;
    std::cout << "Vol Spread:      " << stats.vol_spread << std::endl;
    std::cout << "Avg Hedge Error: " << stats.avg_hedge_error << std::endl;
    std::cout << "Max Hedge Error: " << stats.max_hedge_error << std::endl;
}

void Analyzer::print_attribution(const PnLAttribution& attr) {
    std::cout << "\n=== PnL Attribution ===" << std::endl;
    std::cout << "Delta PnL:       " << attr.delta_pnl << std::endl;
    std::cout << "Gamma PnL:       " << attr.gamma_pnl << std::endl;
    std::cout << "Theta PnL:       " << attr.theta_pnl << std::endl;
    std::cout << "Vega PnL:        " << attr.vega_pnl << std::endl;
    std::cout << "Hedge PnL:       " << attr.hedge_pnl << std::endl;
    std::cout << "Trans. Costs:    " << attr.transaction_costs << std::endl;
    std::cout << "-------------------" << std::endl;
    std::cout << "Total PnL:       " << attr.total_pnl << std::endl;
}

ThetaBleedAttributor::ThetaBleedAttributor(double daily_theta, double hedge_gamma,
                                           double spot_vol, double time_to_expiry)
    : daily_theta_(daily_theta), hedge_gamma_(hedge_gamma), 
      realized_vol_(spot_vol), implied_vol_(spot_vol), time_to_expiry_(time_to_expiry) {}

double ThetaBleedAttributor::compute_theta_bleed() {
    return daily_theta_;
}

double ThetaBleedAttributor::compute_gamma_scalp_pnl(double realized_vol) {
    double vol_diff = realized_vol_ - implied_vol_;
    return hedge_gamma_ * vol_diff * time_to_expiry_ * 100;
}

double ThetaBleedAttributor::compute_net_theta_impact() {
    return daily_theta_ + compute_gamma_scalp_pnl(realized_vol_);
}

}