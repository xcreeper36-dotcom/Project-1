#include "Shell.hpp"
#include <stdexcept>

namespace {
constexpr std::size_t firstArgument = 1;

void createDirectories(Vfs& vfs, const std::string& cwd, const Args& args) {
    std::size_t index = firstArgument;
    bool parents = index < args.size() && args[index] == "-p";
    if (parents) ++index;
    if (index == args.size()) throw std::runtime_error("Usage: mkdir [-p] PATH...");
    for (; index < args.size(); ++index) {
        if (args[index].empty() || args[index].starts_with('-')) {
            throw std::runtime_error("mkdir: invalid path");
        }
        vfs.mkdir(resolve(cwd, args[index]), parents);
    }
}

struct RemoveOptions {
    bool recursive = false;
    bool force = false;
    std::size_t index = firstArgument;

    void flag(char ch) {
        if (ch == 'r') recursive = true;
        else if (ch == 'f') force = true;
        else throw std::runtime_error("rm: unknown option");
    }

    void parse(const Args& args) {
        while (index < args.size() && args[index].starts_with('-')) {
            auto option = args[index++];
            if (option == "--") return;
            if (option == "-") throw std::runtime_error("rm: invalid option");
            for (char ch : option.substr(firstArgument)) flag(ch);
        }
    }
};

void removePaths(Vfs& vfs, const std::string& cwd, const Args& args) {
    RemoveOptions options;
    options.parse(args);
    if (options.index == args.size()) throw std::runtime_error("Usage: rm [-rf] PATH...");
    for (; options.index < args.size(); ++options.index) {
        if (args[options.index].empty()) throw std::runtime_error("rm: empty path");
        vfs.remove(resolve(cwd, args[options.index]), cwd, options.recursive, options.force);
    }
}
}

void Shell::changeVfs(const Args& args) {
    if (args.front() == "mkdir") createDirectories(vfs, cwd, args);
    else if (args.front() == "rm") removePaths(vfs, cwd, args);
    else throw std::runtime_error("Unknown command: " + args.front());
}
