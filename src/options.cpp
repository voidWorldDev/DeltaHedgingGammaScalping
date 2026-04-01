#include "options.hpp"
#include <cmath>
#include <algorithm>

namespace delta_hedge {
constexpr double PI = 3.14159265358979323846;

static double normal_cdf(double x) {
    return 0.5 * (1.0 + std::erf(x / std::sqrt(2.0)));
}

static double normal_pdf(double x) {
    return std::exp(-0.5 * x * x) / std::sqrt(2.0 * PI);
}

double BlackScholes::price(OptionType type, double S, double K, double T,
                          double r, double sigma, double q) {
    if (T <= 0) {
        double intrinsic = (type == OptionType::Call) ? 
            std::max(S - K, 0.0) : std::max(K - S, 0.0);
        return intrinsic;
    }
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double d2 = d1 - sigma * sqrt_T;
    
    double discount = std::exp(-r * T);
    double dividend_discount = std::exp(-q * T);
    
    double call_price = S * dividend_discount * normal_cdf(d1) - K * discount * normal_cdf(d2);
    double put_price = K * discount * normal_cdf(-d2) - S * dividend_discount * normal_cdf(-d1);
    
    return (type == OptionType::Call) ? call_price : put_price;
}

Greeks BlackScholes::compute_greeks(OptionType type, double S, double K, double T,
                                    double r, double sigma, double q) {
    Greeks g;
    
    if (T <= 0) {
        g.delta = (type == OptionType::Call) ? (S > K ? 1.0 : 0.0) : (S < K ? -1.0 : 0.0);
        g.gamma = 0.0;
        g.theta = 0.0;
        g.vega = 0.0;
        g.rho = 0.0;
        return g;
    }
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double d2 = d1 - sigma * sqrt_T;
    
    double discount = std::exp(-r * T);
    double dividend_discount = std::exp(-q * T);
    double sqrt_2pi = std::sqrt(2.0 * PI);
    
    double nd1 = normal_cdf(d1);
    double nd2 = normal_cdf(d2);
    double n_d1 = normal_cdf(-d1);
    double n_d2 = normal_cdf(-d2);
    double pdf_d1 = normal_pdf(d1);
    
    g.delta = (type == OptionType::Call) ? 
        dividend_discount * nd1 : -dividend_discount * n_d1;
    
    g.gamma = dividend_discount * pdf_d1 / (S * sigma * sqrt_T);
    
    double theta_common = -S * sigma * pdf_d1 / (2.0 * sqrt_T);
    if (type == OptionType::Call) {
        g.theta = theta_common - r * K * discount * nd2 + q * S * dividend_discount * nd1;
    } else {
        g.theta = theta_common + r * K * discount * n_d2 - q * S * dividend_discount * n_d1;
    }
    g.theta /= 365.0;
    
    g.vega = S * sqrt_T * dividend_discount * pdf_d1 / 100.0;
    
    g.rho = (type == OptionType::Call) ? 
        K * T * discount * nd2 / 100.0 : -K * T * discount * n_d2 / 100.0;
    
    return g;
}

double BlackScholes::delta(OptionType type, double S, double K, double T,
                           double r, double sigma, double q) {
    if (T <= 0) {
        return (type == OptionType::Call) ? (S > K ? 1.0 : 0.0) : (S < K ? -1.0 : 0.0);
    }
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double dividend_discount = std::exp(-q * T);
    double nd1 = normal_cdf(d1);
    double n_d1 = normal_cdf(-d1);
    
    return (type == OptionType::Call) ? 
        dividend_discount * nd1 : -dividend_discount * n_d1;
}

double BlackScholes::gamma(double S, double K, double T, 
                           double r, double sigma, double q) {
    if (T <= 0) return 0.0;
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double dividend_discount = std::exp(-q * T);
    double pdf_d1 = normal_pdf(d1);
    
    return dividend_discount * pdf_d1 / (S * sigma * sqrt_T);
}

double BlackScholes::theta(OptionType type, double S, double K, double T,
                           double r, double sigma, double q) {
    if (T <= 0) return 0.0;
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double d2 = d1 - sigma * sqrt_T;
    
    double discount = std::exp(-r * T);
    double dividend_discount = std::exp(-q * T);
    double pdf_d1 = normal_pdf(d1);
    double nd1 = normal_cdf(d1);
    double nd2 = normal_cdf(d2);
    double n_d1 = normal_cdf(-d1);
    double n_d2 = normal_cdf(-d2);
    
    double theta_common = -S * sigma * pdf_d1 / (2.0 * sqrt_T);
    double theta;
    
    if (type == OptionType::Call) {
        theta = theta_common - r * K * discount * nd2 + q * S * dividend_discount * nd1;
    } else {
        theta = theta_common + r * K * discount * n_d2 - q * S * dividend_discount * n_d1;
    }
    
    return theta / 365.0;
}

double BlackScholes::vega(double S, double K, double T,
                          double r, double sigma, double q) {
    if (T <= 0) return 0.0;
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double dividend_discount = std::exp(-q * T);
    double pdf_d1 = normal_pdf(d1);
    
    return S * sqrt_T * dividend_discount * pdf_d1 / 100.0;
}

double BlackScholes::rho(OptionType type, double S, double K, double T,
                         double r, double sigma, double q) {
    if (T <= 0) return 0.0;
    
    double sqrt_T = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * sigma * sigma) * T) / (sigma * sqrt_T);
    double d2 = d1 - sigma * sqrt_T;
    
    double discount = std::exp(-r * T);
    double nd2 = normal_cdf(d2);
    double n_d2 = normal_cdf(-d2);
    
    return (type == OptionType::Call) ? 
        K * T * discount * nd2 / 100.0 : -K * T * discount * n_d2 / 100.0;
}

double BlackScholes::implied_vol(OptionType type, double market_price, double S,
                                 double K, double T, double r, double q,
                                 double initial_vol, int max_iter) {
    double sigma = initial_vol;
    double lower = 0.001;
    double upper = 5.0;
    
    for (int i = 0; i < max_iter; ++i) {
        double bs_price = price(type, S, K, T, r, sigma, q);
        double diff = market_price - bs_price;
        
        if (std::abs(diff) < 1e-8) break;
        
        double vega_val = vega(S, K, T, r, sigma, q);
        if (std::abs(vega_val) < 1e-10) break;
        
        double adjustment = diff / vega_val;
        sigma += adjustment;
        
        if (sigma <= lower) {
            sigma = (lower + upper) / 2;
        } else if (sigma >= upper) {
            sigma = (lower + upper) / 2;
        }
    }
    
    return sigma;
}

Option::Option(OptionType type, double strike, double expiry)
    : type_(type), strike_(strike), expiry_(expiry) {}

double Option::price(double S, double r, double sigma, double q) const {
    return BlackScholes::price(type_, S, strike_, expiry_, r, sigma, q);
}

Greeks Option::greeks(double S, double r, double sigma, double q) const {
    return BlackScholes::compute_greeks(type_, S, strike_, expiry_, r, sigma, q);
}

}