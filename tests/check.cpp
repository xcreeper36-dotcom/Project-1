#include "TestSupport.hpp"

namespace {
using namespace testing;

void testParser() {
    const auto result = launch("ls \"two words\" 'x y' \"\"\ncd /\nexit\n");
    succeeded(result);
    contains(result, "ls [two words] [x y] []");
    contains(result, "cd [/]");
    contains(result, "@");
}

void testErrors() {
    errors(launch("nonsense\ncd a b\nls \"unfinished\nexit x\nexit\n"), four);
}

void testStartup() {
    save(folder / "start.txt", "unknown\nls \"next line\"\nexit\n");
    const auto result = launch("", "--vfs sample.zip --script build/test-data/start.txt");
    succeeded(result);
    contains(result, "vfs=sample.zip");
    contains(result, "script=build/test-data/start.txt");
    contains(result, "Error: Unknown command");
    contains(result, "ls [next line]");
}

void testInvalidOptions() {
    failed(launch("", "--script"));
    failed(launch("", "--unknown x"));
    failed(launch("", "--script build/test-data/does-not-exist.txt"));
}

}

int main() {
    try {
        std::filesystem::create_directories(testing::folder);
        testing::run(testParser, "parser");
        testing::run(testErrors, "errors");
        testing::run(testStartup, "startup");
        testing::run(testInvalidOptions, "invalid options");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
