#include <CLI/CLI.hpp>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <locale.h>
#include <string>
#include <vector>
#include <unistd.h>

namespace {

bool sync_file(const std::string &path, bool data_only, bool filesystem_only)
{
    constexpr int open_flags = O_RDONLY | O_NONBLOCK;
    int fd = open(path.c_str(), open_flags);
    if (fd == -1) {
        const int read_error = errno;
        fd = open(path.c_str(), O_WRONLY | O_NONBLOCK);
        if (fd == -1) {
            std::fprintf(stderr, "sync: cannot open '%s': %s\n",
                         path.c_str(), std::strerror(read_error));
            return false;
        }
    }

    bool success = true;
    const int flags = fcntl(fd, F_GETFL);
    if (flags == -1 || fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) == -1) {
        std::fprintf(stderr, "sync: cannot clear nonblocking mode for '%s': %s\n",
                     path.c_str(), std::strerror(errno));
        success = false;
    } else {
        int result;
#if defined(__linux__)
        if (filesystem_only) {
            result = syncfs(fd);
        } else
#endif
        if (data_only) {
            result = fdatasync(fd);
        } else {
            result = fsync(fd);
        }

        if (result == -1) {
            std::fprintf(stderr, "sync: cannot synchronize '%s': %s\n",
                         path.c_str(), std::strerror(errno));
            success = false;
        }
    }

    if (close(fd) == -1) {
        std::fprintf(stderr, "sync: cannot close '%s': %s\n", path.c_str(),
                     std::strerror(errno));
        success = false;
    }

    return success;
}

} // namespace

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "");

    CLI::App app{"Synchronize cached writes to persistent storage."};
    app.set_help_flag("-h,--help");

    std::vector<std::string> files;
#if defined(__linux__)
    bool data_only = false;
    bool filesystem_only = false;
    CLI::Option *data_option =
        app.add_flag("-d,--data", data_only,
                     "Synchronize file data without unneeded metadata");
    CLI::Option *filesystem_option =
        app.add_flag("-f,--file-system", filesystem_only,
                     "Synchronize the file systems containing the files");
    data_option->excludes(filesystem_option);
#endif
    app.add_option("files", files,
                   "Files or file systems to synchronize")->expected(-1);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &error) {
        return app.exit(error);
    }

#if defined(__linux__)
    if (data_only && files.empty()) {
        std::fputs("sync: --data requires at least one file operand\n", stderr);
        return 1;
    }
#endif

    if (files.empty()) {
        ::sync();
        return 0;
    }

    bool failed = false;
    for (const std::string &path : files) {
#if defined(__linux__)
        failed = !sync_file(path, data_only, filesystem_only) || failed;
#else
        failed = !sync_file(path, false, false) || failed;
#endif
    }

    return failed ? 1 : 0;
}
