#ifndef MARKET_HPP
#define MARKET_HPP

#include <cmath>
#include <random>
#include <vector>
#include <functional>

namespace delta_hedge {

struct MarketData {
    double spot;
    double risk_free_rate;
    double dividend_yield;
    double current_time;
};

class MarketSimulator {
public:
    MarketSimulator(double spot, double drift, double volatility,
                    double dividend_yield = 0.0, double jump_intensity = 0.0,
                    double jump_mean = 0.0, double jump_vol = 0.0);

    void set_seed(unsigned int seed);
    double simulate_next_price(double dt);
    double simulate_path(std::vector<double>& prices, double T, int steps);
    
    double get_drift() const { return drift_; }
    double get_volatility() const { return volatility_; }
    double get_dividend_yield() const { return dividend_yield_; }

private:
    double spot_;
    double drift_;
    double volatility_;
    double dividend_yield_;
    double jump_intensity_;
    double jump_mean_;
    double jump_vol_;
    std::mt19937_64 rng_;
    std::normal_distribution<> normal_;
    std::poisson_distribution<> poisson_;
};

class VolatilitySurface {
public:
    VolatilitySurface();
    void set_implied_vol(double strike, double expiry, double vol);
    double get_implied_vol(double strike, double expiry) const;
    double get_realized_vol(const std::vector<double>& prices, double dt) const;
    void set_skew(double slope) { skew_ = slope; }
    void set_term_structure(const std::vector<double>& term_vols);

private:
    struct VolPoint {
        double strike;
        double expiry;
        double vol;
    };
    std::vector<VolPoint> surface_;
    double skew_;
    std::vector<double> term_vols_;
};

}

#endif