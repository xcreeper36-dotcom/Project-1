#pragma once
#include "Parser.hpp"
#include <iosfwd>

class Shell {
    std::string identity;
    bool running = true;
    void execute(const Args& args);
    void stub(const Args& args) const;
public:
    Shell();
    std::string prompt() const;
    bool active() const;
    void handle(const std::string& line);
    void startup(const std::string& path);
    void repl(std::istream& input);
};
