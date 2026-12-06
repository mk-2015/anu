#include <cerrno>
#include <cstdio>
#include <cstring>
#include <locale.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    setlocale(LC_MESSAGES, "");

    if (argc > 1 && !(argc == 2 && std::strcmp(argv[1], "--") == 0)) {
        std::fputs("tty: no options or operands are supported\n", stderr);
        return 2;
    }

    errno = 0;
    if (isatty(STDIN_FILENO) == 0) {
        if (errno != 0 && errno != ENOTTY) {
            std::fprintf(stderr, "tty: %s\n", std::strerror(errno));
            return 2;
        }

        if (std::puts("not a tty") == EOF || std::fflush(stdout) == EOF) {
            std::fputs("tty: failed to write to standard output\n", stderr);
            return 2;
        }
        return 1;
    }

    errno = 0;
    const char *terminal_name = ttyname(STDIN_FILENO);
    if (terminal_name == nullptr) {
        if (errno != 0) {
            std::fprintf(stderr, "tty: %s\n", std::strerror(errno));
        } else {
            std::fputs("tty: cannot determine terminal name\n", stderr);
        }
        return 2;
    }

    if (std::puts(terminal_name) == EOF || std::fflush(stdout) == EOF) {
        std::fputs("tty: failed to write to standard output\n", stderr);
        return 2;
    }

    return 0;
}
