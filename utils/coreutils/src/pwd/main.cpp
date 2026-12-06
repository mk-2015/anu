#include <CLI/CLI.hpp>

#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <locale.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace {

bool has_dot_components(const char *path)
{
    const char *component = path;
    for (const char *current = path;; ++current) {
        if (*current == '/' || *current == '\0') {
            const std::size_t length =
                static_cast<std::size_t>(current - component);
            if ((length == 1 && component[0] == '.') ||
                (length == 2 && component[0] == '.' &&
                 component[1] == '.')) {
                return true;
            }
            if (*current == '\0') {
                return false;
            }
            component = current + 1;
        }
    }
}

bool is_valid_logical_pwd(const char *path)
{
    if (path == nullptr || path[0] != '/' || has_dot_components(path)) {
        return false;
    }

    struct stat pwd_status {};
    struct stat current_status {};
    return stat(path, &pwd_status) == 0 && stat(".", &current_status) == 0 &&
           pwd_status.st_dev == current_status.st_dev &&
           pwd_status.st_ino == current_status.st_ino;
}

bool get_physical_pwd(std::string &path)
{
    path.assign(128, '\0');
    for (;;) {
        if (getcwd(path.data(), path.size()) != nullptr) {
            path.resize(std::strlen(path.c_str()));
            return true;
        }
        if (errno != ERANGE) {
            return false;
        }
        if (path.size() > path.max_size() / 2) {
            errno = ERANGE;
            return false;
        }
        path.resize(path.size() * 2);
    }
}

} // namespace

int main(int argc, char *argv[])
{
    setlocale(LC_MESSAGES, "");

    bool physical = false;
    CLI::App app{"Print the current working directory."};
    app.set_help_flag();
    CLI::Option *logical_option =
        app.add_flag("-L", "Print the logical working directory");
    CLI::Option *physical_option =
        app.add_flag("-P", "Print the physical working directory");

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

    for (const CLI::Option *option : app.parse_order()) {
        if (option == logical_option) {
            physical = false;
        } else if (option == physical_option) {
            physical = true;
        }
    }

    std::string path;
    const char *pwd = std::getenv("PWD");
    if (!physical && is_valid_logical_pwd(pwd)) {
        path = pwd;
    } else if (!get_physical_pwd(path)) {
        std::fprintf(stderr, "pwd: %s\n", std::strerror(errno));
        return 1;
    }

    if (std::printf("%s\n", path.c_str()) < 0 ||
        std::fflush(stdout) == EOF) {
        std::fputs("pwd: failed to write to standard output\n", stderr);
        return 1;
    }

    return 0;
}
