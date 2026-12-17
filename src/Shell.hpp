#pragma once
#include "Parser.hpp"
#include "Vfs.hpp"
#include <iosfwd>

class Shell {
    std::string identity;
    Vfs vfs;
    bool running = true;
    std::string cwd = "/";
    void fileCommand(const Args& args);
    void changeVfs(const Args& args);
    void execute(const Args& args);
public:
    explicit Shell(const std::string& archive = {});
    std::string prompt() const;
    bool active() const;
    void handle(const std::string& line);
    void startup(const std::string& path);
    void repl(std::istream& input);
};
