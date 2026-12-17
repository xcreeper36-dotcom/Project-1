#include "TestSupport.hpp"
#include "../scripts/FixtureZip.hpp"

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
    writeFixture(folder / "sample.zip", {});
    save(folder / "start.txt", "unknown\nls \"next line\"\nexit\n");
    const auto result = launch("", "--vfs build/test-data/sample.zip --script build/test-data/start.txt");
    succeeded(result);
    contains(result, "vfs=build/test-data/sample.zip");
    contains(result, "script=build/test-data/start.txt");
    contains(result, "Error: Unknown command");
    contains(result, "ls [next line]");
}

void testInvalidOptions() {
    failed(launch("", "--script"));
    failed(launch("", "--unknown x"));
    failed(launch("", "--script build/test-data/does-not-exist.txt"));
}

void testArchives() {
    constexpr unsigned highByte = 255;
    const std::string binary{'\0', static_cast<char>(highByte)};
    for (const auto mode : {Compression::Stored, Compression::Deflated}) {
        writeFixture(folder / "data.zip", {{"a/b/c/file.txt", "hello"}, {"binary.dat", binary}}, mode);
        const auto result = launch("vfs-info\nexit\n", "--vfs build/test-data/data.zip");
        succeeded(result);
        contains(result, "dir /a/b/c");
        contains(result, "file /a/b/c/file.txt (5 bytes)");
        contains(result, "file /binary.dat (2 bytes)");
    }
}

void testBadZip() {
    save(folder / "bad.zip", "invalid");
    failed(launch("", "--vfs build/test-data/bad.zip"));
    writeFixture(folder / "bad.zip", {{"../outside", "no"}});
    failed(launch("", "--vfs build/test-data/bad.zip"));
}

}

int main() {
    try {
        std::filesystem::create_directories(testing::folder);
        testing::run(testParser, "parser");
        testing::run(testErrors, "errors");
        testing::run(testStartup, "startup");
        testing::run(testInvalidOptions, "invalid options");
        testing::run(testArchives, "archives");
        testing::run(testBadZip, "bad ZIP");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
