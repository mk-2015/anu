#include <cerrno>
#include <cstdio>
#include <cstring>
#include <locale.h>
#include <unistd.h>

int main()
{
    setlocale(LC_MESSAGES, "");

    errno = 0;
    const char *login_name = getlogin();
    if (login_name == nullptr) {
        if (errno != 0) {
            std::fprintf(stderr, "logname: %s\n", std::strerror(errno));
        } else {
            std::fputs("logname: cannot determine login name\n", stderr);
        }
        return 1;
    }

    if (std::printf("%s\n", login_name) < 0 || std::fflush(stdout) == EOF) {
        std::fputs("logname: failed to write login name\n", stderr);
        return 1;
    }

    return 0;
}