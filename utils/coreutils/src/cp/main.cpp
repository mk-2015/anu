#include <algorithm>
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

enum class LinkMode { Never, CommandLine, All };

struct Options {
    bool force = false;
    bool interactive = false;
    bool no_clobber = false;
    bool update = false;
    bool preserve = false;
    bool recursive = false;
    bool verbose = false;
    bool links_specified = false;
    LinkMode links = LinkMode::Never;
    mode_t creation_mask = 0;
};

struct State {
    bool failed = false;
    std::vector<std::pair<dev_t, ino_t>> active_directories;
};

void report_error(const std::string &source, const std::string &destination,
                  int error)
{
    std::fprintf(stderr, "cp: cannot copy '%s' to '%s': %s\n", source.c_str(),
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
            } else if (argument == "--interactive") {
                options.interactive = true;
                options.no_clobber = false;
            } else if (argument == "--no-clobber") {
                options.no_clobber = true;
                options.interactive = false;
            } else if (argument == "--update") {
                options.update = true;
            } else if (argument == "--preserve") {
                options.preserve = true;
            } else if (argument == "--recursive") {
                options.recursive = true;
            } else if (argument == "--verbose") {
                options.verbose = true;
            } else if (argument == "--help") {
                show_help = true;
            } else if (argument == "--version") {
                show_version = true;
            } else {
                std::fprintf(stderr, "cp: unrecognized option '%s'\n",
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
                    break;
                case 'i':
                    options.interactive = true;
                    options.no_clobber = false;
                    break;
                case 'n':
                    options.no_clobber = true;
                    options.interactive = false;
                    break;
                case 'u':
                    options.update = true;
                    break;
                case 'p':
                    options.preserve = true;
                    break;
                case 'R':
                case 'r':
                    options.recursive = true;
                    break;
                case 'H':
                    options.links = LinkMode::CommandLine;
                    options.links_specified = true;
                    break;
                case 'L':
                    options.links = LinkMode::All;
                    options.links_specified = true;
                    break;
                case 'P':
                    options.links = LinkMode::Never;
                    options.links_specified = true;
                    break;
                case 'v':
                    options.verbose = true;
                    break;
                default:
                    std::fprintf(stderr, "cp: invalid option -- '%c'\n",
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

std::string join_path(const std::string &parent, const std::string &name)
{
    if (parent.empty() || parent == ".") {
        return parent == "." ? "./" + name : name;
    }
    if (parent == "/") {
        return "/" + name;
    }
    return parent + "/" + name;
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

bool prompt_before_overwrite(const std::string &destination)
{
    std::fprintf(stderr, "cp: overwrite '%s'? ", destination.c_str());
    std::fflush(stderr);
    char answer[64];
    if (std::fgets(answer, sizeof(answer), stdin) == nullptr) {
        return false;
    }
    return answer[0] == 'y' || answer[0] == 'Y';
}

bool destination_exists(const std::string &path, struct stat &status,
                        bool &exists)
{
    if (lstat(path.c_str(), &status) == 0) {
        exists = true;
        return true;
    }
    if (errno == ENOENT) {
        exists = false;
        return true;
    }
    return false;
}

bool approve_overwrite(const std::string &source,
                       const std::string &destination,
                       const struct stat &source_status, const Options &options,
                       bool &exists)
{
    struct stat destination_status {};
    if (!destination_exists(destination, destination_status, exists)) {
        const int error = errno;
        report_error(source, destination, error);
        return false;
    }
    if (!exists) {
        return true;
    }
    if (options.no_clobber) {
        return false;
    }
    if (options.update) {
        struct stat followed_destination {};
        if (stat(destination.c_str(), &followed_destination) == 0 &&
            (followed_destination.st_mtim.tv_sec >
                 source_status.st_mtim.tv_sec ||
             (followed_destination.st_mtim.tv_sec ==
                  source_status.st_mtim.tv_sec &&
              followed_destination.st_mtim.tv_nsec >=
                  source_status.st_mtim.tv_nsec))) {
            return false;
        }
    }
    if (options.interactive && !prompt_before_overwrite(destination)) {
        return false;
    }
    return true;
}

bool same_file(const struct stat &source_status, const std::string &destination)
{
    struct stat destination_status {};
    return stat(destination.c_str(), &destination_status) == 0 &&
           source_status.st_dev == destination_status.st_dev &&
           source_status.st_ino == destination_status.st_ino;
}

bool copy_data(int source_fd, int destination_fd)
{
    char buffer[64 * 1024];
    while (true) {
        const ssize_t count = read(source_fd, buffer, sizeof(buffer));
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
                write(destination_fd, buffer + offset,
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

bool preserve_fd_metadata(int destination_fd, const struct stat &status,
                          const std::string &source,
                          const std::string &destination, State &state)
{
    bool success = true;
    if (fchown(destination_fd, status.st_uid, status.st_gid) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    if (fchmod(destination_fd, status.st_mode & 07777) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    const struct timespec times[2] = {status.st_atim, status.st_mtim};
    if (futimens(destination_fd, times) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    return success;
}

bool copy_regular_file(const std::string &source,
                       const std::string &destination,
                       const struct stat &status, const Options &options,
                       State &state)
{
    bool exists = false;
    if (!approve_overwrite(source, destination, status, options, exists)) {
        return !state.failed;
    }
    if (exists && same_file(status, destination)) {
        report_error(source, destination, EINVAL);
        state.failed = true;
        return false;
    }
    const int source_fd = open(source.c_str(), O_RDONLY | O_CLOEXEC);
    if (source_fd == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    int flags = O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC;
    int destination_fd =
        open(destination.c_str(), flags, status.st_mode & 0777);
    if (destination_fd == -1 && options.force && exists) {
        if (unlink(destination.c_str()) == 0) {
            destination_fd =
                open(destination.c_str(), flags, status.st_mode & 0777);
        }
    }
    if (destination_fd == -1) {
        const int error = errno;
        close(source_fd);
        report_error(source, destination, error);
        state.failed = true;
        return false;
    }
    bool success = copy_data(source_fd, destination_fd);
    if (!success) {
        report_error(source, destination, errno);
        state.failed = true;
    }
    if (options.preserve) {
        preserve_fd_metadata(destination_fd, status, source, destination,
                             state);
    }
    if (close(source_fd) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    if (close(destination_fd) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    if (success && options.verbose) {
        std::printf("'%s' -> '%s'\n", source.c_str(), destination.c_str());
    }
    return success;
}

bool read_link(const std::string &path, std::string &target)
{
    std::size_t size = 256;
    while (size <= 1024 * 1024) {
        std::vector<char> buffer(size);
        const ssize_t length =
            readlink(path.c_str(), buffer.data(), buffer.size());
        if (length == -1) {
            return false;
        }
        if (static_cast<std::size_t>(length) < buffer.size()) {
            target.assign(buffer.data(), static_cast<std::size_t>(length));
            return true;
        }
        size *= 2;
    }
    errno = ENAMETOOLONG;
    return false;
}

bool copy_symlink(const std::string &source, const std::string &destination,
                  const struct stat &status, const Options &options,
                  State &state)
{
    std::string target;
    if (!read_link(source, target)) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    bool exists = false;
    if (!approve_overwrite(source, destination, status, options, exists)) {
        return !state.failed;
    }
    if (exists) {
        struct stat destination_status {};
        if (lstat(destination.c_str(), &destination_status) == 0 &&
            status.st_dev == destination_status.st_dev &&
            status.st_ino == destination_status.st_ino) {
            report_error(source, destination, EINVAL);
            state.failed = true;
            return false;
        }
        if (unlink(destination.c_str()) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            return false;
        }
    }
    if (symlink(target.c_str(), destination.c_str()) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    if (options.preserve) {
        if (lchown(destination.c_str(), status.st_uid, status.st_gid) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
        }
        const struct timespec times[2] = {status.st_atim, status.st_mtim};
        if (utimensat(AT_FDCWD, destination.c_str(), times,
                      AT_SYMLINK_NOFOLLOW) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
        }
    }
    if (options.verbose) {
        std::printf("'%s' -> '%s'\n", source.c_str(), destination.c_str());
    }
    return true;
}

bool resolve_path(const std::string &path, std::string &resolved)
{
    char *value = realpath(path.c_str(), nullptr);
    if (value == nullptr) {
        return false;
    }
    resolved.assign(value);
    std::free(value);
    return true;
}

bool destination_is_inside(const std::string &source,
                           const std::string &destination)
{
    std::string source_path;
    if (!resolve_path(source, source_path)) {
        return false;
    }
    std::string destination_path;
    if (!resolve_path(destination, destination_path)) {
        const std::size_t slash = destination.find_last_of('/');
        const std::string parent =
            slash == std::string::npos
                ? "."
                : (slash == 0 ? "/" : destination.substr(0, slash));
        const std::string name = slash == std::string::npos
                                     ? destination
                                     : destination.substr(slash + 1);
        std::string resolved_parent;
        if (!resolve_path(parent, resolved_parent)) {
            return false;
        }
        destination_path = join_path(resolved_parent, name);
    }
    if (destination_path == source_path) {
        return true;
    }
    if (source_path == "/") {
        return true;
    }
    return destination_path.size() > source_path.size() &&
           destination_path.compare(0, source_path.size(), source_path) == 0 &&
           destination_path[source_path.size()] == '/';
}

bool set_path_metadata(const std::string &source,
                       const std::string &destination,
                       const struct stat &status, State &state)
{
    bool success = true;
    if (chown(destination.c_str(), status.st_uid, status.st_gid) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    if (chmod(destination.c_str(), status.st_mode & 07777) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    const struct timespec times[2] = {status.st_atim, status.st_mtim};
    if (utimensat(AT_FDCWD, destination.c_str(), times, 0) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        success = false;
    }
    return success;
}

bool copy_node(const std::string &source, const std::string &destination,
               const Options &options, bool command_line, State &state);

bool copy_directory(const std::string &source, const std::string &destination,
                    const struct stat &status, const Options &options,
                    State &state)
{
    if (!options.recursive) {
        report_error(source, destination, EISDIR);
        state.failed = true;
        return false;
    }
    if (destination_is_inside(source, destination)) {
        report_error(source, destination, EINVAL);
        state.failed = true;
        return false;
    }
    const auto identity = std::make_pair(status.st_dev, status.st_ino);
    if (std::find(state.active_directories.begin(),
                  state.active_directories.end(), identity) !=
        state.active_directories.end()) {
        report_error(source, destination, ELOOP);
        state.failed = true;
        return false;
    }
    state.active_directories.push_back(identity);
    struct stat destination_status {};
    bool destination_is_directory = false;
    if (stat(destination.c_str(), &destination_status) == 0) {
        destination_is_directory = S_ISDIR(destination_status.st_mode);
    } else if (errno != ENOENT) {
        report_error(source, destination, errno);
        state.failed = true;
        state.active_directories.pop_back();
        return false;
    }
    bool created = false;
    if (!destination_is_directory) {
        struct stat link_status {};
        const bool exists = lstat(destination.c_str(), &link_status) == 0;
        if (exists) {
            report_error(source, destination, ENOTDIR);
            state.failed = true;
            state.active_directories.pop_back();
            return false;
        }
        if (mkdir(destination.c_str(), (status.st_mode & 0777) | 0700) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            state.active_directories.pop_back();
            return false;
        }
        if (chmod(destination.c_str(), 0700) == -1) {
            report_error(source, destination, errno);
            state.failed = true;
            state.active_directories.pop_back();
            return false;
        }
        created = true;
    }
    DIR *directory = opendir(source.c_str());
    if (directory == nullptr) {
        report_error(source, destination, errno);
        state.failed = true;
        state.active_directories.pop_back();
        return false;
    }
    errno = 0;
    while (dirent *entry = readdir(directory)) {
        const std::string name(entry->d_name);
        if (name == "." || name == "..") {
            errno = 0;
            continue;
        }
        copy_node(join_path(source, name), join_path(destination, name),
                  options, false, state);
        errno = 0;
    }
    if (errno != 0) {
        report_error(source, destination, errno);
        state.failed = true;
    }
    if (closedir(directory) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
    }
    if (options.preserve) {
        set_path_metadata(source, destination, status, state);
    } else if (created &&
               chmod(destination.c_str(),
                     (status.st_mode & 0777) & ~options.creation_mask) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
    }
    if (options.verbose) {
        std::printf("'%s' -> '%s'\n", source.c_str(), destination.c_str());
    }
    state.active_directories.pop_back();
    return !state.failed;
}

bool copy_node(const std::string &source, const std::string &destination,
               const Options &options, bool command_line, State &state)
{
    struct stat link_status {};
    if (lstat(source.c_str(), &link_status) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    const bool follow_link =
        options.links == LinkMode::All ||
        (options.links == LinkMode::CommandLine && command_line) ||
        (!options.recursive && !options.links_specified);
    struct stat status = link_status;
    if (S_ISLNK(link_status.st_mode) && follow_link &&
        stat(source.c_str(), &status) == -1) {
        report_error(source, destination, errno);
        state.failed = true;
        return false;
    }
    if (S_ISLNK(link_status.st_mode) && !follow_link) {
        return copy_symlink(source, destination, link_status, options, state);
    }
    if (S_ISDIR(status.st_mode)) {
        return copy_directory(source, destination, status, options, state);
    }
    if (!S_ISREG(status.st_mode)) {
        report_error(source, destination, ENOTSUP);
        state.failed = true;
        return false;
    }
    return copy_regular_file(source, destination, status, options, state);
}

void print_help()
{
    std::fputs(
        "Usage: cp [OPTION]... SOURCE DEST\n"
        "   or: cp [OPTION]... SOURCE... DIRECTORY\n"
        "Copy SOURCE to DEST, or multiple SOURCEs to DIRECTORY.\n\n"
        "  -f             remove and retry if a destination cannot be opened\n"
        "  -i             prompt before overwriting\n"
        "  -n             do not overwrite an existing file\n"
        "  -p             preserve mode, ownership, and timestamps\n"
        "  -R, -r         copy directories recursively\n"
        "  -H, -L, -P     control symbolic-link handling\n"
        "  -u             copy only when the source is newer\n"
        "  -v             explain what is being done\n"
        "      --help     display this help and exit\n"
        "      --version  output version information and exit\n",
        stdout);
}

} // namespace

int main(int argc, char **argv)
{
    Options options;
    options.creation_mask = umask(0);
    umask(options.creation_mask);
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
        std::puts("cp (ANU coreutils)");
        return 0;
    }
    if (operands.size() < 2) {
        std::fputs("cp: missing file operand\n", stderr);
        return 1;
    }
    const std::string target = operands.back();
    struct stat target_status {};
    const bool target_is_directory =
        stat(target.c_str(), &target_status) == 0 &&
        S_ISDIR(target_status.st_mode);
    const std::size_t source_count = operands.size() - 1;
    if (source_count > 1 && !target_is_directory) {
        std::fprintf(stderr,
                     "cp: target '%s' is not a directory\n", target.c_str());
        return 1;
    }
    State state;
    for (std::size_t i = 0; i < source_count; ++i) {
        const std::string &source = operands[i];
        std::string destination = target;
        if (target_is_directory) {
            const std::string name = base_name(source);
            if (name.empty() || name == "/" || name == "." || name == "..") {
                report_error(source, target, EINVAL);
                state.failed = true;
                continue;
            }
            destination = join_path(target, name);
        }
        copy_node(source, destination, options, true, state);
    }
    if (std::fflush(stdout) == EOF) {
        std::fputs("cp: write error\n", stderr);
        state.failed = true;
    }
    return state.failed ? 1 : 0;
}