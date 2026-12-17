#include "Shell.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
constexpr std::size_t commandSize = 1;
constexpr std::size_t firstArgument = 1;
constexpr std::size_t secondArgument = 2;
constexpr std::size_t thirdArgument = 3;
constexpr std::size_t onePathSize = 2;
constexpr std::size_t optionsAndPathSize = 4;
constexpr std::size_t defaultTailCount = 10;
constexpr unsigned utf8ContinuationMask = 0xc0;
constexpr unsigned utf8Continuation = 0x80;

const std::string& fileData(const Vfs& vfs, const std::string& path) {
    const auto& entry = vfs.get(path);
    if (entry.directory) throw std::runtime_error("Is a directory: " + path);
    if (entry.data.find('\0') != std::string::npos) throw std::runtime_error("Not a text file: " + path);
    return entry.data;
}

void listFiles(const Vfs& vfs, const std::string& cwd, const Args& args) {
    bool hidden = args.size() > commandSize && args[firstArgument] == "-a";
    const auto pathIndex = hidden ? secondArgument : firstArgument;
    if (args.size() > pathIndex + 1) throw std::runtime_error("Usage: ls [-a] [path]");
    auto path = args.size() > pathIndex ? args[pathIndex] : cwd;
    if (path.starts_with('-')) throw std::runtime_error("Usage: ls [-a] [path]");
    for (const auto& name : vfs.list(resolve(cwd, path), hidden)) std::cout << name << '\n';
}

void changeDirectory(const Vfs& vfs, std::string& cwd, const Args& args) {
    if (args.size() > onePathSize) throw std::runtime_error("Usage: cd [path]");
    auto path = resolve(cwd, args.size() == onePathSize ? args[firstArgument] : "/");
    if (!vfs.get(path).directory) throw std::runtime_error("Not a directory: " + path);
    cwd = path;
}

std::string reversed(const std::string& line) {
    std::vector<std::string> chars;
    for (unsigned char ch : line) {
        if (!chars.empty() && (ch & utf8ContinuationMask) == utf8Continuation) {
            chars.back() += static_cast<char>(ch);
        } else {
            chars.emplace_back(1, static_cast<char>(ch));
        }
    }
    std::string result;
    for (auto it = chars.rbegin(); it != chars.rend(); ++it) result += *it;
    return result;
}

void reverseFile(const Vfs& vfs, const std::string& cwd, const Args& args) {
    if (args.size() <= commandSize) throw std::runtime_error("Usage: rev FILE...");
    for (std::size_t i = firstArgument; i < args.size(); ++i) {
        std::istringstream input(fileData(vfs, resolve(cwd, args[i])));
        std::string line;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::cout << reversed(line) << '\n';
        }
    }
}

std::size_t count(const std::string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos) {
        throw std::runtime_error("tail: invalid line count");
    }
    return std::stoull(text);
}

void tailFile(const Vfs& vfs, const std::string& cwd, const Args& args) {
    bool custom = args.size() == optionsAndPathSize && args[firstArgument] == "-n";
    if (!custom && args.size() != onePathSize) throw std::runtime_error("Usage: tail [-n N] FILE");
    auto limit = custom ? count(args[secondArgument]) : defaultTailCount;
    auto path = resolve(cwd, args[custom ? thirdArgument : firstArgument]);
    std::istringstream input(fileData(vfs, path));
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) lines.push_back(line);
    auto start = lines.size() - std::min(limit, lines.size());
    for (auto i = start; i < lines.size(); ++i) std::cout << lines[i] << '\n';
}
}

void Shell::fileCommand(const Args& args) {
    const auto& name = args.front();
    if (name == "ls") listFiles(vfs, cwd, args);
    else if (name == "cd") changeDirectory(vfs, cwd, args);
    else if (name == "rev") reverseFile(vfs, cwd, args);
    else if (name == "tail") tailFile(vfs, cwd, args);
    else if (name == "pwd") {
        if (args.size() != commandSize) throw std::runtime_error("Usage: pwd");
        std::cout << cwd << '\n';
    } else throw std::runtime_error("Unknown command: " + name);
}
