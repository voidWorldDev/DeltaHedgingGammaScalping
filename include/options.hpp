#ifndef OPTIONS_HPP
#define OPTIONS_HPP

#include <cmath>
#include <functional>

namespace delta_hedge {

enum class OptionType { Call, Put };
enum class ExerciseStyle { European, American };

struct Greeks {
    double delta;
    double gamma;
    double theta;
    double vega;
    double rho;
};

class BlackScholes {
public:
    static double price(OptionType type, double S, double K, double T, 
                        double r, double sigma, double q = 0.0);
    
    static Greeks compute_greeks(OptionType type, double S, double K, double T,
                                 double r, double sigma, double q = 0.0);
    
    static double delta(OptionType type, double S, double K, double T,
                        double r, double sigma, double q = 0.0);
    
    static double gamma(double S, double K, double T, 
                        double r, double sigma, double q = 0.0);
    
    static double theta(OptionType type, double S, double K, double T,
                        double r, double sigma, double q = 0.0);
    
    static double vega(double S, double K, double T,
                       double r, double sigma, double q = 0.0);
    
    static double rho(OptionType type, double S, double K, double T,
                      double r, double sigma, double q = 0.0);
    
    static double implied_vol(OptionType type, double market_price, double S, 
                              double K, double T, double r, double q = 0.0,
                              double initial_vol = 0.3, int max_iter = 100);
};

class Option {
public:
    Option(OptionType type, double strike, double expiry);
    
    double get_strike() const { return strike_; }
    double get_expiry() const { return expiry_; }
    OptionType get_type() const { return type_; }
    
    double price(double S, double r, double sigma, double q = 0.0) const;
    Greeks greeks(double S, double r, double sigma, double q = 0.0) const;

private:
    OptionType type_;
    double strike_;
    double expiry_;
};

}

#endif