#include "config.hpp"

#include <fstream>
#include <limits>
#include <sstream>

namespace {

std::string stripComment(const std::string& line) {
    std::string result = line;
    const std::size_t hash = result.find('#');
    if (hash != std::string::npos) {
        result.erase(hash);
    }
    const std::size_t slash = result.find("//");
    if (slash != std::string::npos) {
        result.erase(slash);
    }
    return result;
}

bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

[[noreturn]] void fail(const std::string& path, int line, const std::string& message) {
    std::ostringstream out;
    out << path;
    if (line > 0) {
        out << ':' << line;
    }
    out << ": " << message;
    throw ConfigError(out.str());
}

std::string nextDataLine(std::ifstream& input, const std::string& path, int& line_number) {
    std::string line;
    while (std::getline(input, line)) {
        ++line_number;
        const std::string cleaned = stripComment(line);
        if (!isBlank(cleaned)) {
            return cleaned;
        }
    }
    fail(path, line_number, "unexpected end of file");
}

template <typename T>
T parseNumber(std::istringstream& stream, const std::string& path, int line,
              const std::string& name) {
    T value{};
    if (!(stream >> value)) {
        fail(path, line, "invalid value for " + name);
    }
    return value;
}

void expectWord(std::istringstream& stream, const std::string& expected,
                const std::string& path, int line, const std::string& name) {
    std::string word;
    if (!(stream >> word)) {
        fail(path, line, "missing value for " + name);
    }
    if (word != expected) {
        fail(path, line, "unsupported " + name + " '" + word + "' (expected '" + expected + "')");
    }
}

void checkPositive(double value, const std::string& path, int line, const std::string& name) {
    if (!(value > 0.0)) {
        fail(path, line, name + " must be positive");
    }
}

} // namespace

Config parseConfigFile(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw ConfigError("cannot open input file '" + path + "'");
    }

    std::string line;
    if (!std::getline(input, line) || !std::getline(input, line)) {
        throw ConfigError(path + ": the first two lines are missing");
    }

    Config config;
    config.input_path = path;
    int line_number = 2;

    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        expectWord(stream, "lj", path, line_number, "units");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        expectWord(stream, "none", path, line_number, "data file");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        expectWord(stream, "lj", path, line_number, "force style");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.epsilon = parseNumber<double>(stream, path, line_number, "epsilon");
        config.sigma = parseNumber<double>(stream, path, line_number, "sigma");
        checkPositive(config.epsilon, path, line_number, "epsilon");
        checkPositive(config.sigma, path, line_number, "sigma");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.nx = parseNumber<int>(stream, path, line_number, "nx");
        config.ny = parseNumber<int>(stream, path, line_number, "ny");
        config.nz = parseNumber<int>(stream, path, line_number, "nz");
        if (config.nx <= 0 || config.ny <= 0 || config.nz <= 0) {
            fail(path, line_number, "nx, ny and nz must be positive");
        }
        const long long atoms = 4LL * config.nx * config.ny * config.nz;
        if (atoms > std::numeric_limits<int>::max()) {
            fail(path, line_number, "too many atoms for 32-bit atom indices");
        }
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.nsteps = parseNumber<long long>(stream, path, line_number, "number of steps");
        if (config.nsteps < 0) {
            fail(path, line_number, "number of steps must be non-negative");
        }
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.dt = parseNumber<double>(stream, path, line_number, "time step");
        checkPositive(config.dt, path, line_number, "time step");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.initial_temperature =
            parseNumber<double>(stream, path, line_number, "initial temperature");
        checkPositive(config.initial_temperature, path, line_number, "initial temperature");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.density = parseNumber<double>(stream, path, line_number, "density");
        checkPositive(config.density, path, line_number, "density");
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.neighbor_interval =
            parseNumber<int>(stream, path, line_number, "neighbor interval");
        if (config.neighbor_interval <= 0) {
            fail(path, line_number, "neighbor interval must be positive");
        }
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.cutoff = parseNumber<double>(stream, path, line_number, "cutoff");
        config.skin = parseNumber<double>(stream, path, line_number, "skin");
        checkPositive(config.cutoff, path, line_number, "cutoff");
        if (config.skin < 0.0) {
            fail(path, line_number, "skin must be non-negative");
        }
    }
    {
        const std::string text = nextDataLine(input, path, line_number);
        std::istringstream stream(text);
        config.output_interval =
            parseNumber<int>(stream, path, line_number, "output interval");
        if (config.output_interval < 0) {
            fail(path, line_number, "output interval must be non-negative");
        }
    }

    return config;
}
