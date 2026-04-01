#include "portfolio.hpp"
#include "options.hpp"
#include <cmath>
#include <sstream>

namespace delta_hedge {

Portfolio::Portfolio(double initial_cash) 
    : cash_(initial_cash), hedge_position_(0), avg_hedge_price_(0.0),
      option_quantity_(0), option_strike_(0), option_expiry_(0),
      option_entry_price_(0), option_implied_vol_(0), cumulative_pnl_(0) {}

void Portfolio::add_option(long quantity, double strike, double expiry,
                           double entry_price, double implied_vol) {
    option_quantity_ = quantity;
    option_strike_ = strike;
    option_expiry_ = expiry;
    option_entry_price_ = entry_price;
    option_implied_vol_ = implied_vol;
}

void Portfolio::add_underlying(long quantity, double price) {
    hedge_position_ = quantity;
    avg_hedge_price_ = price;
}

void Portfolio::update_market(double spot, double risk_free_rate) {
    (void)spot; (void)risk_free_rate;
}

void Portfolio::update_option_greeks(double price, const Greeks& greeks) {
    (void)price; (void)greeks;
}

double Portfolio::get_underlying_value(double spot) const {
    return hedge_position_ * spot;
}

double Portfolio::get_option_value(double option_price, long quantity) const {
    return option_price * quantity;
}

double Portfolio::total_value(double spot, double option_price) const {
    return cash_ + get_underlying_value(spot) + get_option_value(option_price, option_quantity_);
}

void Portfolio::set_hedge_position(long position) {
    hedge_position_ = position;
}

PnLAttribution Portfolio::compute_pnl_attribution(double spot, double option_price,
                                                 double prev_spot, double prev_option_price,
                                                 const Greeks& greeks, const Greeks& prev_greeks,
                                                 double transaction_costs) {
    PnLAttribution attr;
    
    double spot_change = spot - prev_spot;
    double delta_change = greeks.delta - prev_greeks.delta;
    
    attr.delta_pnl = prev_greeks.delta * spot_change;
    attr.gamma_pnl = 0.5 * prev_greeks.gamma * spot_change * spot_change;
    attr.theta_pnl = prev_greeks.theta * (1.0 / 252.0);
    attr.vega_pnl = 0.0;
    attr.hedge_pnl = hedge_position_ * (spot - prev_spot);
    attr.transaction_costs = transaction_costs;
    attr.total_pnl = attr.delta_pnl + attr.gamma_pnl + attr.theta_pnl + 
                    attr.vega_pnl + attr.hedge_pnl - attr.transaction_costs;
    
    cumulative_pnl_ += attr.total_pnl;
    
    return attr;
}

void Portfolio::record_snapshot(double time, double spot, const Greeks& greeks,
                                double option_price, double hedge_pnl) {
    HedgeSnapshot snap;
    snap.time = time;
    snap.spot = spot;
    snap.option_price = option_price;
    snap.delta = greeks.delta;
    snap.gamma = greeks.gamma;
    snap.theta = greeks.theta;
    snap.hedge_position = hedge_position_;
    snap.hedge_pnl = hedge_pnl;
    snap.cumulative_pnl = cumulative_pnl_;
    snapshots_.push_back(snap);
}

}