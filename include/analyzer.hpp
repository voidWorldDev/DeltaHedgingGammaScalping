#ifndef ANALYZER_HPP
#define ANALYZER_HPP

#include <vector>
#include <string>
#include <map>

namespace delta_hedge {

struct PnLAttribution;

struct SimulationStats {
    double mean_pnl;
    double std_pnl;
    double sharpe_ratio;
    double max_drawdown;
    double win_rate;
    double avg_win;
    double avg_loss;
    double total_transaction_costs;
    double realized_vol;
    double implied_vol;
    double vol_spread;
    double avg_hedge_error;
    double max_hedge_error;
};

struct HedgeFrequencyAnalysis {
    double optimal_frequency;
    double pnl_per_trade;
    double total_trades;
    double frequency_sensitivity;
};

class Analyzer {
public:
    Analyzer();
    
    void add_result(double pnl, double transaction_costs, double hedge_error,
                    double realized_vol, double implied_vol);
    
    SimulationStats compute_statistics() const;
    HedgeFrequencyAnalysis analyze_optimal_frequency(
        const std::vector<double>& pnl_by_frequency,
        const std::vector<double>& frequencies);
    
    static void compare_realized_vs_implied(double realized_vol, double implied_vol,
                                            double& spread, std::string& interpretation);
    
    static void print_summary(const SimulationStats& stats);
    static void print_attribution(const PnLAttribution& attr);

private:
    std::vector<double> pnls_;
    std::vector<double> costs_;
    std::vector<double> hedge_errors_;
    std::vector<double> realized_vols_;
    std::vector<double> implied_vols_;
};

class ThetaBleedAttributor {
public:
    ThetaBleedAttributor(double daily_theta, double hedge_gamma, 
                         double spot_vol, double time_to_expiry);
    
    double compute_theta_bleed();
    double compute_gamma_scalp_pnl(double realized_vol);
    double compute_net_theta_impact();
    
    void set_realized_vol(double vol) { realized_vol_ = vol; }
    void set_hedge_gamma(double gamma) { hedge_gamma_ = gamma; }

private:
    double daily_theta_;
    double hedge_gamma_;
    double realized_vol_;
    double implied_vol_;
    double time_to_expiry_;
};

}

#endif