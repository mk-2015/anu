#include <CLI/CLI.hpp>

#include <cstdio>
#include <locale.h>
#include <string>

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "");

    CLI::App app{"Print the final component of a pathname."};
    app.set_help_flag();

    std::string pathname;
    std::string suffix;
    app.add_option("string", pathname, "Pathname")->required();
    app.add_option("suffix", suffix, "Suffix to remove");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

    std::string result(pathname);

    if (!result.empty() && result != "//") {
        if (result.find_first_not_of('/') == std::string::npos) {
            result = "/";
        } else {
            while (!result.empty() && result.back() == '/') {
                result.pop_back();
            }

            const std::size_t last_slash = result.find_last_of('/');
            if (last_slash != std::string::npos) {
                result.erase(0, last_slash + 1);
            }

            if (suffix.size() < result.size() &&
                result.compare(result.size() - suffix.size(), suffix.size(),
                               suffix) == 0) {
                result.erase(result.size() - suffix.size());
            }
        }
    }

    if (std::printf("%s\n", result.c_str()) < 0 ||
        std::fflush(stdout) == EOF) {
        std::fputs("basename: failed to write to standard output\n", stderr);
        return 1;
    }

    return 0;
}
