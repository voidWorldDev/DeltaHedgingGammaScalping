#ifndef PORTFOLIO_HPP
#define PORTFOLIO_HPP

#include <vector>
#include <string>
#include <map>

namespace delta_hedge {

struct Greeks;

struct Position {
    double quantity;
    double entry_price;
    double current_price;
};

struct PnLAttribution {
    double delta_pnl;
    double gamma_pnl;
    double theta_pnl;
    double vega_pnl;
    double hedge_pnl;
    double transaction_costs;
    double total_pnl;
};

struct HedgeSnapshot {
    double time;
    double spot;
    double option_price;
    double delta;
    double gamma;
    double theta;
    double hedge_position;
    double hedge_pnl;
    double cumulative_pnl;
};

class Portfolio {
public:
    Portfolio(double initial_cash = 0.0);
    
    void add_option(long quantity, double strike, double expiry, 
                    double entry_price, double implied_vol);
    void add_underlying(long quantity, double price);
    
    void update_market(double spot, double risk_free_rate);
    void update_option_greeks(double price, const Greeks& greeks);
    
    double get_cash() const { return cash_; }
    double get_underlying_value(double spot) const;
    double get_option_value(double option_price, long quantity) const;
    double total_value(double spot, double option_price) const;
    
    long get_hedge_position() const { return hedge_position_; }
    void set_hedge_position(long position);
    
    PnLAttribution compute_pnl_attribution(double spot, double option_price,
                                          double prev_spot, double prev_option_price,
                                          const Greeks& greeks, const Greeks& prev_greeks,
                                          double transaction_costs);
    
    void record_snapshot(double time, double spot, const Greeks& greeks,
                         double option_price, double hedge_pnl);
    
    const std::vector<HedgeSnapshot>& get_snapshots() const { return snapshots_; }
    const std::map<std::string, PnLAttribution>& get_pnl_history() const { return pnl_history_; }

private:
    double cash_;
    long hedge_position_;
    double avg_hedge_price_;
    double option_quantity_;
    double option_strike_;
    double option_expiry_;
    double option_entry_price_;
    double option_implied_vol_;
    
    std::vector<HedgeSnapshot> snapshots_;
    std::map<std::string, PnLAttribution> pnl_history_;
    double cumulative_pnl_;
};

}

#endif