#pragma once
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace testing {
inline const std::filesystem::path folder = "build/test-data";
#ifdef _WIN32
inline const std::string executable = "build\\shell.exe";
#else
inline const std::string executable = "build/shell";
#endif
inline constexpr unsigned zero = 0;
inline constexpr unsigned four = 4;
inline constexpr unsigned three = 3;

struct Result {
    int status;
    std::string output;
};

inline void require(bool valid, const std::string& message) {
    if (!valid) throw std::runtime_error(message);
}

inline void save(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary);
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    require(bool(file), "Cannot write test file");
}

inline std::string load(const std::filesystem::path& path, std::ios::openmode mode = std::ios::binary) {
    std::ifstream file(path, mode);
    require(bool(file), "Cannot read test file");
    return {std::istreambuf_iterator<char>(file), {}};
}

// Options are fixed test literals, not user input.
inline Result launch(const std::string& lines = {}, const std::string& options = {}) {
    std::filesystem::create_directories(folder);
    save(folder / "input.txt", lines);
    const std::string command = executable + " " + options
        + " < build/test-data/input.txt > build/test-data/output.txt 2>&1";
    const auto status = std::system(command.c_str());
    return {status, load(folder / "output.txt", std::ios::in)};
}

inline void contains(const Result& result, const std::string& text) {
    require(result.output.find(text) != std::string::npos, "Missing output: " + text + "\n" + result.output);
}

inline void absent(const Result& result, const std::string& text) {
    require(result.output.find(text) == std::string::npos, "Unexpected output: " + text);
}

inline void succeeded(const Result& result) {
    require(result.status == EXIT_SUCCESS, "Expected success:\n" + result.output);
}

inline void failed(const Result& result) {
    require(result.status != EXIT_SUCCESS, "Expected failure");
    contains(result, "Error:");
}

inline unsigned occurrences(const std::string& text, const std::string& token) {
    unsigned count = zero;
    for (auto pos = text.find(token); pos != std::string::npos; pos = text.find(token, pos + token.size())) {
        ++count;
    }
    return count;
}

inline void errors(const Result& result, unsigned count) {
    succeeded(result);
    require(occurrences(result.output, "Error:") == count, "Wrong number of errors:\n" + result.output);
}

inline void run(void (*test)(), const char* name) {
    test();
    std::cout << "PASS " << name << '\n';
}
}
