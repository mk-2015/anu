#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

enum class Interactive { Never, Once, Always };

struct Options {
    bool force = false;
    bool recursive = false;
    bool directories = false;
    bool verbose = false;
    bool one_file_system = false;
    bool preserve_root = true;
    Interactive interactive = Interactive::Never;
};

struct State {
    bool failed = false;
};

void diagnostic(const std::string &message)
{
    std::fprintf(stderr, "rm: %s\n", message.c_str());
}

void path_error(const std::string &path, int error)
{
    std::fprintf(stderr, "rm: cannot remove '%s': %s\n", path.c_str(),
                 std::strerror(error));
}

bool parse_options(int argc, char **argv, Options &options,
                   std::vector<std::string> &operands, bool &show_help,
                   bool &show_version)
{
    bool options_ended = false;
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (!options_ended && argument == "--") {
            options_ended = true;
            continue;
        }
        if (!options_ended && argument.rfind("--", 0) == 0) {
            if (argument == "--force") {
                options.force = true;
                options.interactive = Interactive::Never;
            } else if (argument == "--recursive") {
                options.recursive = true;
            } else if (argument == "--dir") {
                options.directories = true;
            } else if (argument == "--verbose") {
                options.verbose = true;
            } else if (argument == "--one-file-system") {
                options.one_file_system = true;
            } else if (argument == "--preserve-root") {
                options.preserve_root = true;
            } else if (argument == "--interactive=always") {
                options.interactive = Interactive::Always;
            } else if (argument == "--interactive=once") {
                options.interactive = Interactive::Once;
            } else if (argument == "--interactive=never") {
                options.interactive = Interactive::Never;
            } else if (argument == "--help") {
                show_help = true;
            } else if (argument == "--version") {
                show_version = true;
            } else {
                diagnostic("unrecognized option '" + argument + "'");
                return false;
            }
            continue;
        }
        if (!options_ended && argument.size() > 1 && argument[0] == '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                switch (argument[j]) {
                case 'f':
                    options.force = true;
                    options.interactive = Interactive::Never;
                    break;
                case 'i':
                    options.interactive = Interactive::Always;
                    break;
                case 'I':
                    options.interactive = Interactive::Once;
                    break;
                case 'r':
                case 'R':
                    options.recursive = true;
                    break;
                case 'd':
                    options.directories = true;
                    break;
                case 'v':
                    options.verbose = true;
                    break;
                default: {
                    char message[64];
                    std::snprintf(message, sizeof(message),
                                  "invalid option -- '%c'", argument[j]);
                    diagnostic(message);
                    return false;
                }
                }
            }
            continue;
        }
        options_ended = true;
        operands.push_back(argument);
    }

    return true;
}

bool prompt(const std::string &path, bool directory)
{
    std::fprintf(stderr, "rm: remove %s '%s'? ",
                 directory ? "directory" : "file", path.c_str());
    std::fflush(stderr);

    char answer[64];
    if (std::fgets(answer, sizeof(answer), stdin) == nullptr) {
        return false;
    }
    return answer[0] == 'y' || answer[0] == 'Y';
}

bool confirm_once(std::size_t operands)
{
    std::fprintf(stderr, "rm: remove %zu arguments recursively? ", operands);
    std::fflush(stderr);
    char answer[64];
    if (std::fgets(answer, sizeof(answer), stdin) == nullptr) {
        return false;
    }
    return answer[0] == 'y' || answer[0] == 'Y';
}

void report_removed(const std::string &path, bool directory,
                    const Options &options)
{
    if (!options.verbose) {
        return;
    }
    if (directory) {
        std::fprintf(stdout, "removed directory '%s'\n", path.c_str());
    } else {
        std::fprintf(stdout, "removed '%s'\n", path.c_str());
    }
}

bool should_prompt(const Options &options, const std::string &path,
                   bool directory)
{
    return options.interactive == Interactive::Always &&
           prompt(path, directory);
}

bool remove_entry_at(int parent_fd, const std::string &name,
                     const std::string &display_path, const Options &options,
                     dev_t root_device, State &state)
{
    struct stat status {};
    if (fstatat(parent_fd, name.c_str(), &status, AT_SYMLINK_NOFOLLOW) == -1) {
        if (errno == ENOENT && options.force) {
            return true;
        }
        path_error(display_path, errno);
        state.failed = true;
        return false;
    }

    const bool is_directory = S_ISDIR(status.st_mode);
    if (is_directory && !options.recursive && !options.directories) {
        path_error(display_path, EISDIR);
        state.failed = true;
        return false;
    }

    if (options.interactive == Interactive::Always &&
        !should_prompt(options, display_path, is_directory)) {
        return true;
    }

    if (is_directory && options.recursive) {
        if (options.one_file_system && status.st_dev != root_device) {
            if (unlinkat(parent_fd, name.c_str(), AT_REMOVEDIR) == -1) {
                path_error(display_path, errno);
                state.failed = true;
                return false;
            }
            report_removed(display_path, true, options);
            return true;
        }

        const int directory_fd =
            openat(parent_fd, name.c_str(),
                   O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (directory_fd == -1) {
            path_error(display_path, errno);
            state.failed = true;
            return false;
        }

        struct stat opened_status {};
        int stat_error = 0;
        if (fstat(directory_fd, &opened_status) == -1) {
            stat_error = errno;
        } else if (opened_status.st_dev != status.st_dev ||
                   opened_status.st_ino != status.st_ino) {
            stat_error = EAGAIN;
        }
        if (stat_error != 0) {
            close(directory_fd);
            path_error(display_path, stat_error);
            state.failed = true;
            return false;
        }

        DIR *directory = fdopendir(directory_fd);
        if (directory == nullptr) {
            const int error = errno;
            close(directory_fd);
            path_error(display_path, error);
            state.failed = true;
            return false;
        }

        errno = 0;
        while (dirent *entry = readdir(directory)) {
            const std::string child_name(entry->d_name);
            if (child_name == "." || child_name == "..") {
                errno = 0;
                continue;
            }
            const std::string child_path =
                display_path + (display_path.empty() ||
                                        display_path.back() != '/'
                                    ? "/"
                                    : "") +
                child_name;
            remove_entry_at(dirfd(directory), child_name, child_path, options,
                            root_device, state);
            errno = 0;
        }
        if (errno != 0) {
            path_error(display_path, errno);
            state.failed = true;
        }
        if (closedir(directory) == -1) {
            path_error(display_path, errno);
            state.failed = true;
        }

        if (unlinkat(parent_fd, name.c_str(), AT_REMOVEDIR) == -1) {
            path_error(display_path, errno);
            state.failed = true;
            return false;
        }
        report_removed(display_path, true, options);
        return true;
    }

    const int flags = is_directory ? AT_REMOVEDIR : 0;
    if (unlinkat(parent_fd, name.c_str(), flags) == -1) {
        if (errno == ENOENT && options.force) {
            return true;
        }
        path_error(display_path, errno);
        state.failed = true;
        return false;
    }
    report_removed(display_path, is_directory, options);
    return true;
}

std::string trim_trailing_slashes(const std::string &path)
{
    if (path.empty()) {
        return path;
    }
    std::size_t end = path.find_last_not_of('/');
    if (end == std::string::npos) {
        return "/";
    }
    return path.substr(0, end + 1);
}

bool is_dot_operand(const std::string &path)
{
    const std::string trimmed = trim_trailing_slashes(path);
    const std::size_t slash = trimmed.find_last_of('/');
    const std::string component =
        slash == std::string::npos ? trimmed : trimmed.substr(slash + 1);
    return component == "." || component == "..";
}

bool resolves_to_root(const std::string &path)
{
    char *resolved = realpath(path.c_str(), nullptr);
    if (resolved == nullptr) {
        return false;
    }
    const bool root = std::strcmp(resolved, "/") == 0;
    std::free(resolved);
    return root;
}

bool remove_path(const std::string &path, const Options &options, State &state)
{
    if (is_dot_operand(path)) {
        path_error(path, EINVAL);
        state.failed = true;
        return false;
    }

    const std::string normalized = trim_trailing_slashes(path);
    if (normalized == "/") {
        path_error(path, EBUSY);
        state.failed = true;
        return false;
    }

    const std::size_t slash = normalized.find_last_of('/');
    const std::string parent =
        slash == std::string::npos
            ? "."
            : (slash == 0 ? "/" : normalized.substr(0, slash));
    const std::string name =
        slash == std::string::npos ? normalized : normalized.substr(slash + 1);

    const int parent_fd =
        open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (parent_fd == -1) {
        if (errno == ENOENT && options.force) {
            return true;
        }
        path_error(path, errno);
        state.failed = true;
        return false;
    }

    struct stat status {};
    if (fstatat(parent_fd, name.c_str(), &status, AT_SYMLINK_NOFOLLOW) == -1) {
        const int error = errno;
        close(parent_fd);
        if (error == ENOENT && options.force) {
            return true;
        }
        path_error(path, error);
        state.failed = true;
        return false;
    }

    if (options.recursive && options.preserve_root &&
        S_ISDIR(status.st_mode) && resolves_to_root(path)) {
        close(parent_fd);
        diagnostic("refusing to remove '/' recursively");
        state.failed = true;
        return false;
    }

    const bool result =
        remove_entry_at(parent_fd, name, path, options, status.st_dev, state);
    if (close(parent_fd) == -1) {
        path_error(path, errno);
        state.failed = true;
        return false;
    }
    return result;
}

void print_help()
{
    std::fputs(
        "Usage: rm [OPTION]... FILE...\n"
        "Remove (unlink) the FILE(s).\n\n"
        "  -f             ignore nonexistent files; never prompt\n"
        "  -i             prompt before every removal\n"
        "  -I             prompt once before many removals or recursive removal\n"
        "  -r, -R         remove directories and their contents recursively\n"
        "  -d             remove empty directories\n"
        "  -v             explain what is being done\n"
        "      --one-file-system  do not descend to another file system\n"
        "      --preserve-root    refuse to remove '/' recursively (default)\n"
        "      --interactive=WHEN prompt according to WHEN: always, once, never\n"
        "      --help       display this help and exit\n"
        "      --version    output version information and exit\n",
        stdout);
}

} // namespace

int main(int argc, char **argv)
{
    Options options;
    std::vector<std::string> operands;
    bool show_help = false;
    bool show_version = false;
    if (!parse_options(argc, argv, options, operands, show_help, show_version)) {
        return 2;
    }
    if (show_help) {
        print_help();
        return 0;
    }
    if (show_version) {
        std::puts("rm (ANU coreutils)");
        return 0;
    }
    if (operands.empty()) {
        if (options.force) {
            return 0;
        }
        diagnostic("missing operand");
        return 1;
    }

    if (options.interactive == Interactive::Once &&
        (operands.size() > 3 || options.recursive)) {
        if (!confirm_once(operands.size())) {
            return 0;
        }
        options.interactive = Interactive::Never;
    }

    State state;
    for (const std::string &path : operands) {
        remove_path(path, options, state);
    }

    if (std::fflush(stdout) == EOF) {
        std::fputs("rm: write error\n", stderr);
        state.failed = true;
    }
    return state.failed ? 1 : 0;
}
