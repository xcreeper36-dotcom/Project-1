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

}

int main() {
    try {
        std::filesystem::create_directories(testing::folder);
        testing::run(testParser, "parser");
        testing::run(testErrors, "errors");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
