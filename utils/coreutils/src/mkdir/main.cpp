#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <vector>
#include <unistd.h>

namespace {

struct Options {
    bool parents = false;
    bool verbose = false;
    bool has_mode = false;
    mode_t mode = 0777;
    mode_t creation_mask = 0;
};

void diagnostic(const std::string &message)
{
    std::fprintf(stderr, "mkdir: %s\n", message.c_str());
}

void path_error(const std::string &path, int error)
{
    std::fprintf(stderr, "mkdir: cannot create directory '%s': %s\n",
                 path.c_str(), std::strerror(error));
}

bool parse_symbolic_mode(const std::string &text, mode_t creation_mask,
                         mode_t &result)
{
    mode_t mode = 0777;
    std::size_t position = 0;
    while (position < text.size()) {
        bool user = false;
        bool group = false;
        bool other = false;
        bool who_specified = false;
        while (position < text.size()) {
            const char value = text[position];
            if (value == 'u') {
                user = true;
            } else if (value == 'g') {
                group = true;
            } else if (value == 'o') {
                other = true;
            } else if (value == 'a') {
                user = group = other = true;
            } else {
                break;
            }
            who_specified = true;
            ++position;
        }
        if (!who_specified) {
            user = group = other = true;
        }
        if (position == text.size() ||
            (text[position] != '+' && text[position] != '-' &&
             text[position] != '=')) {
            return false;
        }
        const char operation = text[position++];

        mode_t selected = 0;
        if (user) {
            selected |= S_IRWXU | S_ISUID;
        }
        if (group) {
            selected |= S_IRWXG | S_ISGID;
        }
        if (other) {
            selected |= S_IRWXO | S_ISVTX;
        }

        mode_t permissions = 0;
        while (position < text.size() && text[position] != ',') {
            const char value = text[position++];
            switch (value) {
            case 'r':
                if (user) permissions |= S_IRUSR;
                if (group) permissions |= S_IRGRP;
                if (other) permissions |= S_IROTH;
                break;
            case 'w':
                if (user) permissions |= S_IWUSR;
                if (group) permissions |= S_IWGRP;
                if (other) permissions |= S_IWOTH;
                break;
            case 'x':
            case 'X':
                if (user) permissions |= S_IXUSR;
                if (group) permissions |= S_IXGRP;
                if (other) permissions |= S_IXOTH;
                break;
            case 's':
                if (user) permissions |= S_ISUID;
                if (group) permissions |= S_ISGID;
                break;
            case 't':
                if (other) permissions |= S_ISVTX;
                break;
            case 'u':
            case 'g':
            case 'o': {
                mode_t source_bits = 0;
                if (value == 'u') source_bits = mode & S_IRWXU;
                if (value == 'g') source_bits = (mode & S_IRWXG) >> 3;
                if (value == 'o') source_bits = (mode & S_IRWXO) >> 6;
                if (user) permissions |= source_bits << 6;
                if (group) permissions |= source_bits << 3;
                if (other) permissions |= source_bits;
                break;
            }
            default:
                return false;
            }
        }
        if (!who_specified) {
            selected &= ~(creation_mask & 0777);
            permissions &= ~(creation_mask & 0777);
        }

        if (operation == '+') {
            mode |= permissions;
        } else if (operation == '-') {
            mode &= ~permissions;
        } else {
            mode = (mode & ~selected) | permissions;
        }
        mode &= 07777;

        if (position < text.size()) {
            ++position;
            if (position == text.size()) {
                return false;
            }
        }
    }

    result = mode;
    return true;
}

bool parse_mode(const std::string &text, mode_t creation_mask, mode_t &mode)
{
    if (text.empty()) {
        return false;
    }
    bool numeric = true;
    for (const char digit : text) {
        if (digit < '0' || digit > '7') {
            numeric = false;
            break;
        }
    }
    if (numeric) {
        char *end = nullptr;
        errno = 0;
        const unsigned long value = std::strtoul(text.c_str(), &end, 8);
        if (errno != 0 || end == text.c_str() || *end != '\0' ||
            value > 07777) {
            return false;
        }
        mode = static_cast<mode_t>(value);
        return true;
    }
    return parse_symbolic_mode(text, creation_mask, mode);
}

bool parse_options(int argc, char **argv, Options &options,
                   std::vector<std::string> &directories, bool &show_help,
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
            if (argument == "--parents") {
                options.parents = true;
            } else if (argument == "--verbose") {
                options.verbose = true;
            } else if (argument == "--help") {
                show_help = true;
            } else if (argument == "--version") {
                show_version = true;
            } else if (argument == "--mode") {
                if (i + 1 >= argc) {
                    diagnostic("option '--mode' requires an argument");
                    return false;
                }
                options.has_mode = true;
                if (!parse_mode(argv[++i], options.creation_mask, options.mode)) {
                    diagnostic("invalid mode");
                    return false;
                }
            } else if (argument.rfind("--mode=", 0) == 0) {
                options.has_mode = true;
                if (!parse_mode(argument.substr(7), options.creation_mask,
                                options.mode)) {
                    diagnostic("invalid mode");
                    return false;
                }
            } else {
                std::fprintf(stderr, "mkdir: unrecognized option '%s'\n",
                             argument.c_str());
                return false;
            }
            continue;
        }
        if (!options_ended && argument.size() > 1 && argument[0] == '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                switch (argument[j]) {
                case 'p':
                    options.parents = true;
                    break;
                case 'v':
                    options.verbose = true;
                    break;
                case 'm':
                    options.has_mode = true;
                    if (j + 1 < argument.size()) {
                        if (!parse_mode(argument.substr(j + 1),
                                        options.creation_mask, options.mode)) {
                            diagnostic("invalid mode");
                            return false;
                        }
                    } else if (i + 1 < argc) {
                        if (!parse_mode(argv[++i], options.creation_mask,
                                        options.mode)) {
                            diagnostic("invalid mode");
                            return false;
                        }
                    } else {
                        diagnostic("option requires an argument -- 'm'");
                        return false;
                    }
                    j = argument.size();
                    break;
                default:
                    std::fprintf(stderr, "mkdir: invalid option -- '%c'\n",
                                 argument[j]);
                    return false;
                }
            }
            continue;
        }
        options_ended = true;
        directories.push_back(argument);
    }
    return true;
}

void report_created(const std::string &path, const Options &options)
{
    if (options.verbose) {
        std::printf("mkdir: created directory '%s'\n", path.c_str());
    }
}

bool create_directory(const std::string &path, const Options &options)
{
    if (path.empty()) {
        path_error(path, ENOENT);
        return false;
    }

    if (!options.parents) {
        const mode_t requested_mode = options.has_mode ? options.mode : 0777;
        if (mkdir(path.c_str(), requested_mode) == -1) {
            path_error(path, errno);
            return false;
        }
        if (options.has_mode && chmod(path.c_str(), options.mode) == -1) {
            path_error(path, errno);
            return false;
        }
        report_created(path, options);
        return true;
    }

    const bool absolute = path[0] == '/';
    std::string prefix = absolute ? "/" : "";
    std::vector<std::string> components;
    std::size_t start = 0;
    while (start < path.size()) {
        while (start < path.size() && path[start] == '/') {
            ++start;
        }
        if (start == path.size()) {
            break;
        }
        const std::size_t end = path.find('/', start);
        components.push_back(path.substr(
            start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) {
            break;
        }
        start = end + 1;
    }
    if (components.empty()) {
        prefix = absolute ? "/" : ".";
        components.push_back(prefix);
        prefix.clear();
    }

    const mode_t intermediate_mode =
        ((0777 & ~options.creation_mask) | S_IWUSR | S_IXUSR) & 0777;
    bool success = true;
    for (std::size_t i = 0; i < components.size(); ++i) {
        if (!prefix.empty() && prefix.back() != '/') {
            prefix.push_back('/');
        }
        prefix += components[i];
        const bool final_component = i + 1 == components.size();
        const mode_t desired_mode =
            final_component && options.has_mode
                ? options.mode
                : (final_component ? 0777 & ~options.creation_mask
                                   : intermediate_mode);

        if (mkdir(prefix.c_str(), final_component ? 0777 : 0) == 0) {
            if (chmod(prefix.c_str(), desired_mode) == -1) {
                path_error(prefix, errno);
                success = false;
                continue;
            }
            report_created(prefix, options);
            continue;
        }

        if (errno != EEXIST) {
            path_error(prefix, errno);
            success = false;
            continue;
        }
        struct stat status {};
        if (stat(prefix.c_str(), &status) == -1) {
            path_error(prefix, errno);
            success = false;
        } else if (!S_ISDIR(status.st_mode)) {
            path_error(prefix, ENOTDIR);
            success = false;
        }
    }
    return success;
}

void print_help()
{
    std::fputs(
        "Usage: mkdir [OPTION]... DIRECTORY...\n"
        "Create the DIRECTORY(ies), if they do not already exist.\n\n"
        "  -m, --mode=MODE  set file mode bits\n"
        "  -p, --parents    create parent directories as needed\n"
        "  -v, --verbose    print a message for each created directory\n"
        "      --help       display this help and exit\n"
        "      --version    output version information and exit\n",
        stdout);
}

} // namespace

int main(int argc, char **argv)
{
    Options options;
    options.creation_mask = umask(0);
    umask(options.creation_mask);

    std::vector<std::string> directories;
    bool show_help = false;
    bool show_version = false;
    if (!parse_options(argc, argv, options, directories, show_help,
                       show_version)) {
        return 2;
    }
    if (show_help) {
        print_help();
        return 0;
    }
    if (show_version) {
        std::puts("mkdir (ANU coreutils)");
        return 0;
    }
    if (directories.empty()) {
        diagnostic("missing operand");
        return 1;
    }

    bool failed = false;
    for (const std::string &path : directories) {
        if (!create_directory(path, options)) {
            failed = true;
        }
    }
    if (std::fflush(stdout) == EOF) {
        std::fputs("mkdir: write error\n", stderr);
        failed = true;
    }
    return failed ? 1 : 0;
}
