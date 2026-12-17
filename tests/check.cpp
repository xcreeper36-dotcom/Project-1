#include "TestSupport.hpp"
#include "../scripts/FixtureZip.hpp"

namespace {
using namespace testing;

void testParser() {
    writeFixture(folder / "spaces.zip", {{"two words.txt", "hello\n"}});
    const auto result = launch("rev \"two words.txt\"\ncd /\nexit\n", "--vfs build/test-data/spaces.zip");
    succeeded(result);
    contains(result, "olleh");
    contains(result, "@");
}

void testErrors() {
    errors(launch("nonsense\ncd a b\nls \"unfinished\nexit x\nexit\n"), four);
}

void testStartup() {
    writeFixture(folder / "sample.zip", {});
    save(folder / "start.txt", "unknown\nls /\nexit\n");
    const auto result = launch("", "--vfs build/test-data/sample.zip --script build/test-data/start.txt");
    succeeded(result);
    contains(result, "vfs=build/test-data/sample.zip");
    contains(result, "script=build/test-data/start.txt");
    contains(result, "Error: Unknown command");
    contains(result, "ls /");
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

void testNavigationAndText() {
    writeFixture(folder / "data.zip", {
        {"a/b/notes.txt", "one\ntwo\nthree\n"}, {"a/b/utf8.txt", "Привет\n"}, {".hidden", "hidden"}
    }, Compression::Deflated);
    const auto result = launch(
        "ls -a /\ncd /a/b\npwd\nrev notes.txt\nrev utf8.txt\ntail -n 2 notes.txt\nexit\n",
        "--vfs build/test-data/data.zip");
    succeeded(result);
    for (const auto* value : {".hidden", "/a/b", "eno", "тевирП", "two\nthree"}) {
        contains(result, value);
    }
    absent(result, "Error:");
}

void testTextErrors() {
    errors(launch("rev /missing\ntail -n x /missing\ncd /bad\nexit\n"), three);
}

void testInMemoryOnly() {
    writeFixture(folder / "data.zip", {{"a/file.txt", "hello"}});
    const auto before = load(folder / "data.zip");
    const auto result = launch(
        "mkdir -p \"new dir\"/child\ncd \"new dir\"/child\npwd\ncd /\n"
        "rm /a/file.txt\nrm -r /a\nvfs-info\nexit\n", "--vfs build/test-data/data.zip");
    succeeded(result);
    contains(result, "dir /new dir/child");
    absent(result, "file /a/file.txt");
    absent(result, "Error:");
    require(load(folder / "data.zip") == before, "ZIP must stay unchanged");
    const auto fresh = launch("vfs-info\nexit\n", "--vfs build/test-data/data.zip");
    succeeded(fresh);
    contains(fresh, "file /a/file.txt");
    absent(fresh, "/new dir");
}

void testInvalidMutations() {
    errors(launch("mkdir /a\nmkdir /a\nrm /a\ncd /a\nrm -r /a\n"
                  "cd /\nrm -rf /\nrm -f /missing\nrm -r /a\nexit\n"), four);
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
        testing::run(testNavigationAndText, "navigation and text");
        testing::run(testTextErrors, "text errors");
        testing::run(testInMemoryOnly, "in-memory mutations");
        testing::run(testInvalidMutations, "invalid mutations");
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
