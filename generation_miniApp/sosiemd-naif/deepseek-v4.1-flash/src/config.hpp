#ifndef SOSIEMD_CONFIG_HPP
#define SOSIEMD_CONFIG_HPP

#include <stdexcept>
#include <string>

struct Config {
    std::string input_path = "in.param_analyse";
    double epsilon = 1.0;
    double sigma = 1.0;
    int nx = 0;
    int ny = 0;
    int nz = 0;
    long long nsteps = 0;
    double dt = 0.0;
    double initial_temperature = 0.0;
    double density = 0.0;
    int neighbor_interval = 0;
    double cutoff = 0.0;
    double skin = 0.0;
    int output_interval = 0;
};

class ConfigError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

Config parseConfigFile(const std::string& path);

#endif
