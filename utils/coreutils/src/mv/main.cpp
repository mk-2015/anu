#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace {

struct Options {
    bool force = false;
    bool interactive = false;
    bool no_clobber = false;
    bool update = false;
    bool verbose = false;
    bool no_target_directory = false;
    std::string target_directory;
};

struct State {
    bool failed = false;
};

void report_error(const std::string &source, const std::string &destination,
                  int error)
{
    std::fprintf(stderr, "mv: cannot move '%s' to '%s': %s\n", source.c_str(),
                 destination.c_str(), std::strerror(error));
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
                options.interactive = false;
                options.no_clobber = false;
            } else if (argument == "--interactive") {
                options.interactive = true;
                options.force = false;
                options.no_clobber = false;
            } else if (argument == "--no-clobber") {
                options.no_clobber = true;
                options.interactive = false;
                options.force = false;
            } else if (argument == "--update") {
                options.update = true;
            } else if (argument == "--verbose") {
                options.verbose = true;
            } else if (argument == "--no-target-directory") {
                options.no_target_directory = true;
            } else if (argument == "--target-directory") {
                if (i + 1 >= argc) {
                    std::fputs("mv: option '--target-directory' requires an argument\n",
                               stderr);
                    return false;
                }
                options.target_directory = argv[++i];
                if (options.target_directory.empty()) {
                    std::fputs("mv: option '--target-directory' requires an argument\n",
                               stderr);
                    return false;
                }
            } else if (argument.rfind("--target-directory=", 0) == 0) {
                options.target_directory = argument.substr(19);
                if (options.target_directory.empty()) {
                    std::fputs("mv: option '--target-directory' requires an argument\n",
                               stderr);
                    return false;
                }
            } else if (argument == "--help") {
                show_help = true;
            } else if (argument == "--version") {
                show_version = true;
            } else {
                std::fprintf(stderr, "mv: unrecognized option '%s'\n",
                             argument.c_str());
                return false;
            }
            continue;
        }
        if (!options_ended && argument.size() > 1 && argument[0] == '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                switch (argument[j]) {
                case 'f':
                    options.force = true;
                    options.interactive = false;
                    options.no_clobber = false;
                    break;
                case 'i':
                    options.interactive = true;
                    options.force = false;
                    options.no_clobber = false;
                    break;
                case 'n':
                    options.no_clobber = true;
                    options.interactive = false;
                    options.force = false;
                    break;
                case 'u':
                    options.update = true;
                    break;
                case 'v':
                    options.verbose = true;
                    break;
                case 'T':
                    options.no_target_directory = true;
                    break;
                case 't':
                    if (j + 1 < argument.size()) {
                        options.target_directory = argument.substr(j + 1);
                    } else if (i + 1 < argc) {
                        options.target_directory = argv[++i];
                    } else {
                        std::fputs("mv: option requires an argument -- 't'\n",
                                   stderr);
                        return false;
                    }
                    if (options.target_directory.empty()) {
                        std::fputs("mv: option requires an argument -- 't'\n",
                                   stderr);
                        return false;
                    }
                    j = argument.size();
                    break;
                default:
                    std::fprintf(stderr, "mv: invalid option -- '%c'\n",
                                 argument[j]);
                    return false;
                }
            }
            continue;
        }
        options_ended = true;
        operands.push_back(argument);
    }
    return true;
}

std::string base_name(const std::string &path)
{
    std::string trimmed = path;
    while (trimmed.size() > 1 && trimmed.back() == '/') {
        trimmed.pop_back();
    }
    const std::size_t slash = trimmed.find_last_of('/');
    return slash == std::string::npos ? trimmed : trimmed.substr(slash + 1);
}

std::string join_path(const std::string &parent, const std::string &name)
{
    if (parent.empty()) {
        return name;
    }
    if (parent == "/") {
        return "/" + name;
    }
    if (parent.back() == '/') {
        return parent + name;
    }
    return parent + "/" + name;
}

bool prompt_before_overwrite(const std::string &destination)
{
    std::fprintf(stderr, "mv: overwrite '%s'? ", destination.c_str());
    std::fflush(stderr);
    char answer[64];
    if (std::fgets(answer, sizeof(answer), stdin) == nullptr) {
        return false;
    }
    return answer[0] == 'y' || answer[0] == 'Y';
}

bool timestamp_at_least(const struct stat &left, const struct stat &right)
{
    return left.st_mtim.tv_sec > right.st_mtim.tv_sec ||
           (left.st_mtim.tv_sec == right.st_mtim.tv_sec &&
            left.st_mtim.tv_nsec >= right.st_mtim.tv_nsec);
}

bool destination_is_inside(const std::string &source,
                           const std::string &destination)
{
    char *source_real = realpath(source.c_str(), nullptr);
    if (source_real == nullptr) {
        return false;
    }
    const std::string source_path(source_real);
    std::free(source_real);

    char *destination_real = realpath(destination.c_str(), nullptr);
    std::string destination_path;
    if (destination_real != nullptr) {
        destination_path.assign(destination_real);
        std::free(destination_real);
    } else {
        const std::size_t slash = destination.find_last_of('/');
        const std::string parent =
            slash == std::string::npos
                ? "."
                : (slash == 0 ? "/" : destination.substr(0, slash));
        const std::string name = slash == std::string::npos
                                    ? destination
                                    : destination.substr(slash + 1);
        char *parent_real = realpath(parent.c_str(), nullptr);
        if (parent_real == nullptr) {
            return false;
        }
        destination_path = join_path(parent_real, name);
        std::free(parent_real);
    }

    if (destination_path == source_path || source_path == "/") {
        return true;
    }
    return destination_path.size() > source_path.size() &&
           destination_path.compare(0, source_path.size(), source_path) == 0 &&
           destination_path[source_path.size()] == '/';
}

bool copy_bytes(int input_fd, int output_fd)
{
    char buffer[64 * 1024];
    while (true) {
        const ssize_t count = read(input_fd, buffer, sizeof(buffer));
        if (count == 0) {
            return true;
        }
        if (count == -1) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        ssize_t offset = 0;
        while (offset < count) {
            const ssize_t written =
                write(output_fd, buffer + offset,
                      static_cast<std::size_t>(count - offset));
            if (written == -1 && errno == EINTR) {
                continue;
            }
            if (written <= 0) {
                if (written == 0) {
                    errno = EIO;
                }
                return false;
            }
            offset += written;
        }
    }
}

void preserve_file_metadata(int fd, const struct stat &status,
                            const std::string &source,
                            const std::string &destination)
{
    if (fchown(fd, status.st_uid, status.st_gid) == -1) {
        report_error(source, destination, errno);
    }
    if (fchmod(fd, status.st_mode & 07777) == -1) {
        report_error(source, destination, errno);
    }
    const struct timespec times[2] = {status.st_atim, status.st_mtim};
    if (futimens(fd, times) == -1) {
        report_error(source, destination, errno);
    }
}

void preserve_path_metadata(const std::string &path, const struct stat &status,
                            const std::string &source)
{
    if (chown(path.c_str(), status.st_uid, status.st_gid) == -1) {
        report_error(source, path, errno);
    }
    if (chmod(path.c_str(), status.st_mode & 07777) == -1) {
        report_error(source, path, errno);
    }
    const struct timespec times[2] = {status.st_atim, status.st_mtim};
    if (utimensat(AT_FDCWD, path.c_str(), times, 0) == -1) {
        report_error(source, path, errno);
    }
}

bool remove_hierarchy(const std::string &path, State &state)
{
    struct stat status {};
    if (lstat(path.c_str(), &status) == -1) {
        report_error(path, path, errno);
        state.failed = true;
        return false;
    }
    if (!S_ISDIR(status.st_mode)) {
        if (unlink(path.c_str()) == -1) {
            report_error(path, path, errno);
            state.failed = true;
            return false;
        }
        return true;
    }

    DIR *directory = opendir(path.c_str());
    if (directory == nullptr) {
        report_error(path, path, errno);
        state.failed = true;
        return false;
    }
    errno = 0;
    while (dirent *entry = readdir(directory)) {
        const std::string name(entry->d_name);
        if (name == "." || name == "..") {
            errno = 0;
            continue;
        }
        remove_hierarchy(join_path(path, name), state);
        errno = 0;
    }
    if (errno != 0) {
        report_error(path, path, errno);
        state.failed = true;
    }
    if (closedir(directory) == -1) {
        report_error(path, path, errno);
        state.failed = true;
    }
    if (rmdir(path.c_str()) == -1) {
        report_error(path, path, errno);
        state.failed = true;
        return false;
    }
    return true;
}

bool copy_hierarchy(const std::string &source, const std::string &destination,
                    State &state)
{
    struct stat status {};
    if (lstat(source.c_str(), &status) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }

    if (S_ISLNK(status.st_mode)) {
        std::size_t size = 256;
        std::string target;
        while (size <= 1024 * 1024) {
            std::vector<char> buffer(size);
            const ssize_t length =
                readlink(source.c_str(), buffer.data(), buffer.size());
            if (length == -1) {
                report_error(source, destination, errno);
                state.failed = true;
                return false;
            }
            if (static_cast<std::size_t>(length) < buffer.size()) {
                target.assign(buffer.data(), static_cast<std::size_t>(length));
                break;
            }
            size *= 2;
        }
        if (target.empty() && size > 1024 * 1024) {
            report_error(source, destination, ENAMETOOLONG);
            state.failed = true;
            return false;
        }
        if (symlink(target.c_str(), destination.c_str()) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            return false;
        }
        if (lchown(destination.c_str(), status.st_uid, status.st_gid) == -1) {
            report_error(source, destination, errno);
        }
        const struct timespec times[2] = {status.st_atim, status.st_mtim};
        if (utimensat(AT_FDCWD, destination.c_str(), times,
                      AT_SYMLINK_NOFOLLOW) == -1) {
            report_error(source, destination, errno);
        }
        return true;
    }

    if (S_ISDIR(status.st_mode)) {
        if (mkdir(destination.c_str(), 0700) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            return false;
        }
        DIR *directory = opendir(source.c_str());
        if (directory == nullptr) {
            report_error(source, destination, errno);
            state.failed = true;
            return false;
        }
        bool success = true;
        errno = 0;
        while (dirent *entry = readdir(directory)) {
            const std::string name(entry->d_name);
            if (name == "." || name == "..") {
                errno = 0;
                continue;
            }
            if (!copy_hierarchy(join_path(source, name),
                                join_path(destination, name), state)) {
                success = false;
            }
            errno = 0;
        }
        if (errno != 0) {
            report_error(source, destination, errno);
            state.failed = true;
            success = false;
        }
        if (closedir(directory) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            success = false;
        }
        preserve_path_metadata(destination, status, source);
        return success;
    }

    if (S_ISFIFO(status.st_mode)) {
        if (mkfifo(destination.c_str(), status.st_mode & 07777) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            return false;
        }
        preserve_path_metadata(destination, status, source);
        return true;
    }
    if (!S_ISREG(status.st_mode)) {
        report_error(source, destination, ENOTSUP);
        state.failed = true;
        return false;
    }

    const int input_fd = open(source.c_str(), O_RDONLY | O_CLOEXEC);
    if (input_fd == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    const int output_fd = open(destination.c_str(),
                               O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC,
                               status.st_mode & 0777);
    if (output_fd == -1) {
        const int error = errno;
        close(input_fd);
        report_error(source, destination, error);
        state.failed = true;
        return false;
    }
    bool success = copy_bytes(input_fd, output_fd);
    if (!success) {
        report_error(source, destination, errno);
        state.failed = true;
    }
    preserve_file_metadata(output_fd, status, source, destination);
    if (close(input_fd) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    if (close(output_fd) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    return success;
}

bool remove_existing_destination(const std::string &source,
                                 const std::string &destination,
                                 const struct stat &source_status,
                                 State &state)
{
    struct stat destination_status {};
    if (lstat(destination.c_str(), &destination_status) == -1) {
        if (errno == ENOENT) {
            return true;
        }
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    if (S_ISDIR(source_status.st_mode) != S_ISDIR(destination_status.st_mode)) {
        report_error(source, destination,
                     S_ISDIR(source_status.st_mode) ? ENOTDIR : EISDIR);
        state.failed = true;
        return false;
    }
    const int result = S_ISDIR(destination_status.st_mode)
                           ? rmdir(destination.c_str())
                           : unlink(destination.c_str());
    if (result == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    return true;
}

bool move_one(const std::string &source, const std::string &destination,
              const Options &options, State &state)
{
    struct stat source_status {};
    if (lstat(source.c_str(), &source_status) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    struct stat destination_status {};
    const bool destination_exists =
        lstat(destination.c_str(), &destination_status) == 0;
    if (!destination_exists && errno != ENOENT) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    if (destination_exists) {
        if (source_status.st_dev == destination_status.st_dev &&
            source_status.st_ino == destination_status.st_ino) {
            return true;
        }
        if (options.no_clobber) {
            return true;
        }
        if (options.update &&
            timestamp_at_least(destination_status, source_status)) {
            return true;
        }
        const bool readonly_terminal =
            !options.force && isatty(STDIN_FILENO) &&
            access(destination.c_str(), W_OK) == -1;
        if (!options.force &&
            (options.interactive || readonly_terminal) &&
            !prompt_before_overwrite(destination)) {
            return true;
        }
    }

    if (S_ISDIR(source_status.st_mode) &&
        destination_is_inside(source, destination)) {
        report_error(source, destination, EINVAL);
        state.failed = true;
        return false;
    }

    if (rename(source.c_str(), destination.c_str()) == 0) {
        if (options.verbose) {
            std::printf("renamed '%s' -> '%s'\n", source.c_str(),
                        destination.c_str());
        }
        return true;
    }
    const int rename_error = errno;
    if (rename_error != EXDEV) {
        report_error(source, destination, rename_error);
        state.failed = true;
        return false;
    }

    if (!remove_existing_destination(source, destination, source_status,
                                     state)) {
        return false;
    }
    if (!copy_hierarchy(source, destination, state)) {
        return false;
    }
    if (!remove_hierarchy(source, state)) {
        return false;
    }
    if (options.verbose) {
        std::printf("moved '%s' -> '%s'\n", source.c_str(),
                    destination.c_str());
    }
    return true;
}

void print_help()
{
    std::fputs(
        "Usage: mv [OPTION]... SOURCE DEST\n"
        "   or: mv [OPTION]... SOURCE... DIRECTORY\n"
        "Rename SOURCE to DEST, or move SOURCEs into DIRECTORY.\n\n"
        "  -f             do not prompt before overwriting\n"
        "  -i             prompt before overwriting\n"
        "  -n             do not overwrite an existing file\n"
        "  -u             move only when the source is newer\n"
        "  -v             explain what is being done\n"
        "  -T             treat DEST as a normal file\n"
        "  -t DIRECTORY   move all SOURCEs into DIRECTORY\n"
        "      --help     display this help and exit\n"
        "      --version  output version information and exit\n",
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
        std::puts("mv (ANU coreutils)");
        return 0;
    }

    const bool explicit_target = !options.target_directory.empty();
    if ((explicit_target && options.no_target_directory) ||
        (!explicit_target && operands.size() < 2) ||
        (explicit_target && operands.empty())) {
        std::fputs("mv: missing or conflicting operands\n", stderr);
        return 1;
    }

    std::string target;
    std::size_t source_count = operands.size();
    if (explicit_target) {
        target = options.target_directory;
    } else {
        target = operands.back();
        --source_count;
    }

    struct stat target_status {};
    const bool target_is_directory =
        !options.no_target_directory &&
        stat(target.c_str(), &target_status) == 0 &&
        S_ISDIR(target_status.st_mode);
    if (!target_is_directory && source_count > 1) {
        std::fprintf(stderr, "mv: target '%s' is not a directory\n",
                     target.c_str());
        return 1;
    }
    if (explicit_target && !target_is_directory) {
        std::fprintf(stderr, "mv: target '%s' is not a directory\n",
                     target.c_str());
        return 1;
    }

    State state;
    for (std::size_t i = 0; i < source_count; ++i) {
        const std::string &source = operands[i];
        std::string destination = target;
        if (target_is_directory) {
            const std::string name = base_name(source);
            if (name.empty() || name == "." || name == "..") {
                report_error(source, target, EINVAL);
                state.failed = true;
                continue;
            }
            destination = join_path(target, name);
        }
        move_one(source, destination, options, state);
    }
    if (std::fflush(stdout) == EOF) {
        std::fputs("mv: write error\n", stderr);
        state.failed = true;
    }
    return state.failed ? 1 : 0;
}
