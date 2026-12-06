#include <CLI/CLI.hpp>

#include <cerrno>
#include <cstdio>
#include <cstring>

int main(int argc, char *argv[])
{
    CLI::App app{"Repeatedly output 'n' (or 'N' with -c)."};
    app.set_help_flag("-h,--help");

    bool uppercase = false;
    app.add_flag("-c", uppercase, "Output uppercase 'N'");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

    const char *line = uppercase ? "N\n" : "n\n";
    for (;;) {
        errno = 0;
        if (std::fwrite(line, 1, 2, stdout) != 2) {
            if (errno != 0) {
                std::fprintf(stderr, "no: %s\n", std::strerror(errno));
            } else {
                std::fputs("no: failed to write to standard output\n", stderr);
            }
            return 1;
        }
    }
}
