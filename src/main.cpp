#include "Config.hpp"
#include "Shell.hpp"
#include <iostream>
#include <cstdlib>

int main(int argc, char** argv) {
    try {
        const auto config = Config::read(argc, argv);
        config.print();
        Shell shell(config.vfs);
        shell.startup(config.script);
        shell.repl(std::cin);
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
