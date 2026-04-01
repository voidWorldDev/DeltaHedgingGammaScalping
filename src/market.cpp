#include "market.hpp"
#include <cmath>
#include <algorithm>

namespace delta_hedge {

MarketSimulator::MarketSimulator(double spot, double drift, double volatility,
                                   double dividend_yield, double jump_intensity,
                                   double jump_mean, double jump_vol)
    : spot_(spot), drift_(drift), volatility_(volatility),
      dividend_yield_(dividend_yield), jump_intensity_(jump_intensity),
      jump_mean_(jump_mean), jump_vol_(jump_vol), rng_(std::random_device{}()),
      normal_(0.0, 1.0), poisson_(0.0) {}

void MarketSimulator::set_seed(unsigned int seed) {
    rng_.seed(seed);
}

double MarketSimulator::simulate_next_price(double dt) {
    double z = normal_(rng_);
    double jump = 0.0;
    
    if (jump_intensity_ > 0) {
        int jumps = poisson_(rng_);
        for (int i = 0; i < jumps; ++i) {
            jump += jump_mean_ + jump_vol_ * normal_(rng_);
        }
    }
    
    double drift = (drift_ - dividend_yield_ - 0.5 * volatility_ * volatility_) * dt;
    double diffusion = volatility_ * std::sqrt(dt) * z;
    double new_log_spot = std::log(spot_) + drift + diffusion + jump;
    
    spot_ = std::exp(new_log_spot);
    return spot_;
}

double MarketSimulator::simulate_path(std::vector<double>& prices, double T, int steps) {
    double dt = T / steps;
    prices.resize(steps + 1);
    prices[0] = spot_;
    
    for (int i = 1; i <= steps; ++i) {
        prices[i] = simulate_next_price(dt);
    }
    
    return prices.back();
}

VolatilitySurface::VolatilitySurface() : skew_(0.0) {}

void VolatilitySurface::set_implied_vol(double strike, double expiry, double vol) {
    surface_.push_back({strike, expiry, vol});
}

double VolatilitySurface::get_implied_vol(double strike, double expiry) const {
    if (surface_.empty()) return 0.3;
    
    double atm_vol = 0.3;
    for (const auto& p : surface_) {
        if (std::abs(p.expiry - expiry) < 0.01) {
            atm_vol = p.vol;
            break;
        }
    }
    
    double moneyness = std::log(strike / 100.0);
    return atm_vol + skew_ * moneyness;
}

double VolatilitySurface::get_realized_vol(const std::vector<double>& prices, double dt) const {
    if (prices.size() < 2) return 0.0;
    
    double sum_sq = 0.0;
    for (size_t i = 1; i < prices.size(); ++i) {
        double ret = std::log(prices[i] / prices[i - 1]);
        sum_sq += ret * ret;
    }
    
    double annualized_vol = std::sqrt(sum_sq / (prices.size() - 1) * (252.0 / dt));
    return annualized_vol;
}

void VolatilitySurface::set_term_structure(const std::vector<double>& term_vols) {
    term_vols_ = term_vols;
}

}