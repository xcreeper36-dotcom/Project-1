#pragma once
#include <string>

struct Config {
    std::string vfs;
    std::string script;
    static Config read(int argc, char** argv);
    void print() const;
};
