#include "FixtureZip.hpp"
#include <cstdlib>
#include <iostream>

namespace {
const std::filesystem::path folder = "build/fixtures";
constexpr unsigned char binaryHigh = 255;
constexpr unsigned char binaryLast = 17;

void createArchives() {
    std::filesystem::create_directories(folder);
    const std::string binary{'\0', static_cast<char>(binaryHigh), static_cast<char>(binaryLast)};
    writeFixture(folder / "minimal.zip", {});
    writeFixture(folder / "files.zip", {
        {"alpha.txt", "first\nsecond\n"}, {"two words.txt", "hello world\n"},
        {".hidden", "private\n"}, {"data.bin", binary}
    });
    writeFixture(folder / "nested.zip", {
        {"home/student/docs/notes.txt", "one\ntwo\nthree\n"},
        {"home/student/docs/utf8.txt", "Привет\n"},
        {"home/student/empty/", ""}, {"root.txt", "0123456789\n"}
    }, Compression::Deflated);
}
}

int main() {
    try {
        createArchives();
        std::cout << "Created ZIP fixtures in " << folder.string() << '\n';
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
