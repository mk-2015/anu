#include <CLI/CLI.hpp>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main(int argc, char *argv[])
{
    CLI::App app{"Repeatedly output a line with all specified STRINGs, or 'y'."};
    app.set_help_flag("-h,--help");
    app.set_version_flag("--version", "ANU yes");

    std::vector<std::string> strings;
    app.add_option("strings", strings, "Strings to repeat")->expected(-1);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

    std::string line;
    if (strings.empty()) {
        line = "y";
    } else {
        for (std::size_t i = 0; i < strings.size(); ++i) {
            if (i != 0) {
                line.push_back(' ');
            }
            line += strings[i];
        }
    }
    line.push_back('\n');

    for (;;) {
        errno = 0;
        if (std::fwrite(line.data(), 1, line.size(), stdout) != line.size()) {
            if (errno != 0) {
                std::fprintf(stderr, "yes: %s\n", std::strerror(errno));
            } else {
                std::fputs("yes: failed to write to standard output\n", stderr);
            }
            return 1;
        }
    }
}
