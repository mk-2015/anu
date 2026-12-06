#include "printf.hpp"

#include <clocale>
#include <cstdio>
#include <string>
#include <vector>

int main(int argc, char **argv)
{
    std::setlocale(LC_ALL, "");
    if (argc < 2) {
        std::fputs("printf: missing format operand\n", stderr);
        return 2;
    }

    std::vector<std::string> arguments;
    for (int i = 2; i < argc; ++i) {
        arguments.emplace_back(argv[i]);
    }

    bool had_error = false;
    if (!anu::printf_util::execute(argv[1], arguments, had_error)) {
        had_error = true;
    }
    if (std::fflush(stdout) == EOF) {
        std::fputs("printf: write error\n", stderr);
        had_error = true;
    }
    return had_error ? 1 : 0;
}
