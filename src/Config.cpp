#include "Config.hpp"
#include <iostream>
#include <stdexcept>

namespace {
constexpr int firstOption = 1;

void assign(std::string& field, const std::string& value) {
    if (!field.empty()) throw std::runtime_error("Duplicate option");
    if (value.empty() || value.starts_with("--")) throw std::runtime_error("Missing option value");
    field = value;
}
}

Config Config::read(int argc, char** argv) {
    Config config;
    for (int i = firstOption; i < argc; ++i) {
        const std::string key = argv[i];
        if (++i >= argc) throw std::runtime_error("Missing value: " + key);
        if (key == "--vfs") assign(config.vfs, argv[i]);
        else if (key == "--script") assign(config.script, argv[i]);
        else throw std::runtime_error("Unknown option: " + key);
    }
    return config;
}

void Config::print() const {
    std::cout << "vfs=" << vfs << "\nscript=" << script << '\n';
}
