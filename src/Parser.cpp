#include "Parser.hpp"
#include <cctype>
#include <stdexcept>

namespace {
struct Parser {
    Args args;
    std::string token;
    char quote = '\0';
    bool escaped = false;
    bool started = false;

    void flush() {
        if (started) args.push_back(token);
        token.clear();
        started = false;
    }

    void quoted(char ch) {
        if (ch == quote) quote = '\0';
        else if (ch == '\\' && quote == '"') escaped = true;
        else token += ch;
    }

    void feed(char ch) {
        if (escaped) {
            token += ch;
            escaped = false;
        } else if (quote) {
            quoted(ch);
        } else if (std::isspace(static_cast<unsigned char>(ch))) {
            flush();
        } else {
            started = true;
            if (ch == '"' || ch == '\'') quote = ch;
            else if (ch == '\\') escaped = true;
            else token += ch;
        }
    }
};
}

Args parse(const std::string& line) {
    Parser parser;
    for (char ch : line) parser.feed(ch);
    if (parser.quote || parser.escaped) throw std::runtime_error("Unclosed quote or escape");
    parser.flush();
    return parser.args;
}
