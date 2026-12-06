#include <CLI/CLI.hpp>

#include <cstdio>
#include <locale.h>
#include <string>

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "");

    CLI::App app{"Print the directory portion of a pathname."};
    app.set_help_flag();

    std::string input;
    app.add_option("string", input, "Pathname")->required();

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

    std::string result = input;

    if (input.empty()) {
        result = ".";
    } else if (input == "//") {
        result = "//";
    } else if (input.find_first_not_of('/') == std::string::npos) {
        result = "/";
    } else {
        while (!result.empty() && result.back() == '/') {
            result.pop_back();
        }

        const std::size_t last_slash = result.find_last_of('/');
        if (last_slash == std::string::npos) {
            result = ".";
        } else {
            result.erase(last_slash);
            while (result.size() > 1 && result.back() == '/') {
                result.pop_back();
            }
            if (result.empty()) {
                result = "/";
            }

            const bool has_special_double_slash =
                input.size() >= 2 && input[0] == '/' && input[1] == '/' &&
                (input.size() == 2 || input[2] != '/');
            if (has_special_double_slash && result == "/") {
                result = "//";
            }
        }
    }

    if (std::printf("%s\n", result.c_str()) < 0 ||
        std::fflush(stdout) == EOF) {
        std::fputs("dirname: failed to write to standard output\n", stderr);
        return 1;
    }

    return 0;
}
