#include "Shell.hpp"
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <pwd.h>
#endif

namespace {
constexpr std::size_t commandSize = 1;
constexpr std::size_t singleArgument = 2;
constexpr std::size_t hostCapacity = 256;

std::string environment(const char* primary, const char* secondary) {
    const char* value = std::getenv(primary);
    if (!value || !*value) value = std::getenv(secondary);
    return value && *value ? value : "unknown";
}

std::string username() {
#ifndef _WIN32
    if (const auto* account = getpwuid(geteuid())) return account->pw_name;
#endif
    return environment("USER", "USERNAME");
}

std::string hostname() {
    char buffer[hostCapacity]{};
#ifdef _WIN32
    DWORD length = sizeof buffer;
    if (GetComputerNameA(buffer, &length)) return buffer;
#else
    if (!gethostname(buffer, sizeof buffer)) return buffer;
#endif
    return environment("HOSTNAME", "COMPUTERNAME");
}
}

Shell::Shell(const std::string& archive) : identity(username() + "@" + hostname()) {
    vfs.load(archive);
}
std::string Shell::prompt() const { return identity + ":/$ "; }
bool Shell::active() const { return running; }

void Shell::stub(const Args& args) const {
    if (args.front() == "cd" && args.size() > singleArgument) {
        throw std::runtime_error("cd: expected at most one path");
    }
    std::cout << args.front();
    for (std::size_t i = commandSize; i < args.size(); ++i) {
        std::cout << " [" << args[i] << "]";
    }
    std::cout << '\n';
}

void Shell::execute(const Args& args) {
    if (args.empty()) return;
    if (args.front() == "exit") {
        if (args.size() != commandSize) throw std::runtime_error("exit: unexpected argument");
        running = false;
    } else if (args.front() == "vfs-info") {
        if (args.size() != commandSize) throw std::runtime_error("vfs-info: unexpected argument");
        vfs.info();
    } else if (args.front() == "ls" || args.front() == "cd") {
        stub(args);
    } else {
        throw std::runtime_error("Unknown command: " + args.front());
    }
}

void Shell::handle(const std::string& line) {
    try {
        execute(parse(line));
    } catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << '\n';
    }
}

void Shell::repl(std::istream& input) {
    std::string line;
    while (active()) {
        std::cout << prompt() << std::flush;
        if (!std::getline(input, line)) break;
        handle(line);
    }
}

void Shell::startup(const std::string& path) {
    if (path.empty()) return;
    std::ifstream script(path);
    if (!script) throw std::runtime_error("Cannot open startup script: " + path);
    std::string line;
    while (active() && std::getline(script, line)) {
        std::cout << prompt() << line << '\n';
        handle(line);
    }
}
