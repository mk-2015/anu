#include "ls.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <ctime>
#include <grp.h>
#include <iostream>
#include <pwd.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace anu::ls {
namespace {

std::string printable_name(const std::string &name, bool quote)
{
    if (!quote) {
        return name;
    }

    std::string output;
    std::mbstate_t state {};
    for (std::size_t offset = 0; offset < name.size();) {
        wchar_t character = 0;
        const std::size_t length =
            std::mbrtowc(&character, name.data() + offset,
                         name.size() - offset, &state);
        if (length == static_cast<std::size_t>(-1) ||
            length == static_cast<std::size_t>(-2)) {
            output.push_back('?');
            state = {};
            ++offset;
            continue;
        }
        if (length == 0) {
            break;
        }
        if (character == L'\t' || !std::iswprint(character)) {
            output.push_back('?');
        } else {
            output.append(name, offset, length);
        }
        offset += length;
    }
    return output;
}

int display_width(const std::string &text)
{
    int width = 0;
    std::mbstate_t state {};
    for (std::size_t offset = 0; offset < text.size();) {
        wchar_t character = 0;
        const std::size_t length =
            std::mbrtowc(&character, text.data() + offset,
                         text.size() - offset, &state);
        if (length == static_cast<std::size_t>(-1) ||
            length == static_cast<std::size_t>(-2)) {
            ++width;
            ++offset;
            state = {};
            continue;
        }
        if (length == 0) {
            break;
        }
        const int character_width = ::wcwidth(character);
        width += character_width < 0 ? 1 : character_width;
        offset += length;
    }
    return width;
}

int terminal_width()
{
    const char *columns = std::getenv("COLUMNS");
    if (columns != nullptr && *columns != '\0') {
        char *end = nullptr;
        errno = 0;
        const long value = std::strtol(columns, &end, 10);
        if (errno == 0 && end != columns && *end == '\0' &&
            value > 0 && value <= 100000) {
            return static_cast<int>(value);
        }
    }

    struct winsize size {};
    if (isatty(STDOUT_FILENO) && ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
        size.ws_col > 0) {
        return size.ws_col;
    }
    return 80;
}

std::string marked_name(const Entry &entry, const Options &options)
{
    std::string name = printable_name(entry.name, options.quote_nonprintable);
    if (!options.classify || !entry.status_valid) {
        return name;
    }

    if (S_ISDIR(entry.status.st_mode)) {
        name.push_back('/');
    } else if (options.marks == MarkMode::Types) {
        if (entry.is_symlink) {
            name.push_back('@');
        } else if (S_ISFIFO(entry.status.st_mode)) {
            name.push_back('|');
        } else if ((entry.status.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) !=
                   0) {
            name.push_back('*');
        }
    }
    return name;
}

std::uintmax_t block_count(const Entry &entry, bool kilobytes)
{
    if (!entry.status_valid || entry.status.st_blocks < 0) {
        return 0;
    }
    const auto blocks = static_cast<std::uintmax_t>(entry.status.st_blocks);
    return kilobytes ? (blocks + 1U) / 2U : blocks;
}

std::string entry_prefix(const Entry &entry, const Options &options)
{
    std::string prefix;
    if (options.inode) {
        prefix += std::to_string(
            static_cast<std::uintmax_t>(entry.status.st_ino));
        prefix.push_back(' ');
    }
    if (options.blocks) {
        prefix += std::to_string(block_count(entry, options.kilobytes));
        prefix.push_back(' ');
    }
    return prefix;
}

std::string owner_name(uid_t uid, bool numeric)
{
    if (!numeric) {
        if (const struct passwd *owner = getpwuid(uid); owner != nullptr) {
            return owner->pw_name;
        }
    }
    return std::to_string(static_cast<std::uintmax_t>(uid));
}

std::string group_name(gid_t gid, bool numeric)
{
    if (!numeric) {
        if (const struct group *group = getgrgid(gid); group != nullptr) {
            return group->gr_name;
        }
    }
    return std::to_string(static_cast<std::uintmax_t>(gid));
}

std::string permissions(mode_t mode)
{
    char type = '-';
    if (S_ISDIR(mode)) {
        type = 'd';
    } else if (S_ISCHR(mode)) {
        type = 'c';
    } else if (S_ISBLK(mode)) {
        type = 'b';
    } else if (S_ISFIFO(mode)) {
        type = 'p';
    } else if (S_ISLNK(mode)) {
        type = 'l';
    } else if (S_ISSOCK(mode)) {
        type = 's';
    }

    std::string result(10, '-');
    result[0] = type;
    const mode_t bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP, S_IWGRP,
        S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH,
    };
    const char letters[] = {'r', 'w', 'x', 'r', 'w', 'x', 'r', 'w', 'x'};
    for (std::size_t i = 0; i < 9; ++i) {
        if ((mode & bits[i]) != 0) {
            result[i + 1] = letters[i];
        }
    }

    if ((mode & S_ISUID) != 0) {
        result[3] = (mode & S_IXUSR) != 0 ? 's' : 'S';
    }
    if ((mode & S_ISGID) != 0) {
        result[6] = (mode & S_IXGRP) != 0 ? 's' : 'S';
    }
    if (S_ISDIR(mode) && (mode & S_ISVTX) != 0) {
        result[9] = (mode & S_IXOTH) != 0 ? 't' : 'T';
    }
    return result;
}

std::string formatted_time(std::time_t timestamp)
{
    const std::time_t now = std::time(nullptr);
    std::tm now_local {};
    std::tm file_local {};
    if (localtime_r(&now, &now_local) == nullptr ||
        localtime_r(&timestamp, &file_local) == nullptr) {
        return "??? ?? ????";
    }

    std::tm cutoff_local = now_local;
    cutoff_local.tm_mon -= 6;
    cutoff_local.tm_isdst = -1;
    const std::time_t cutoff = std::mktime(&cutoff_local);
    const bool show_year = timestamp < cutoff || timestamp > now;

    char buffer[128];
    const char *format = show_year ? "%b %e  %Y" : "%b %e %H:%M";
    if (std::strftime(buffer, sizeof(buffer), format, &file_local) == 0) {
        return "??? ?? ????";
    }
    return buffer;
}

std::string link_contents(const std::string &path, State &state)
{
    std::string result(256, '\0');
    for (;;) {
        const ssize_t length =
            readlink(path.c_str(), result.data(), result.size());
        if (length == -1) {
            report_path_error(path, errno);
            state.failed = true;
            return {};
        }
        if (static_cast<std::size_t>(length) < result.size()) {
            result.resize(static_cast<std::size_t>(length));
            return result;
        }
        if (result.size() > result.max_size() / 2) {
            diagnostic("symbolic link target is too long: '" + path + "'");
            state.failed = true;
            return {};
        }
        result.resize(result.size() * 2);
    }
}

void print_prefix(const Entry &entry, const Options &options)
{
    std::cout << entry_prefix(entry, options);
}

void print_long_entry(const Entry &entry, const Options &options, State &state)
{
    const struct stat &status = entry.status;
    std::cout << permissions(status.st_mode) << ' ' << status.st_nlink << ' ';
    if (options.show_owner) {
        std::cout << owner_name(status.st_uid, options.numeric_ids) << ' ';
    }
    if (options.show_group) {
        std::cout << group_name(status.st_gid, options.numeric_ids) << ' ';
    }

    if (S_ISCHR(status.st_mode) || S_ISBLK(status.st_mode)) {
        std::cout << static_cast<std::uintmax_t>(status.st_rdev);
    } else {
        std::cout << status.st_size;
    }
    std::cout << ' ' << formatted_time(selected_time(entry, options.time_field))
              << ' ' << marked_name(entry, options);

    if (entry.is_symlink && !entry.followed) {
        const std::string target = link_contents(entry.path, state);
        if (!target.empty()) {
            std::cout << " -> "
                      << printable_name(target, options.quote_nonprintable);
        }
    }
    std::cout << '\n';
}

void print_entry(const Entry &entry, const Options &options, State &state)
{
    if (!entry.status_valid) {
        std::cout << printable_name(entry.name, options.quote_nonprintable)
                  << '\n';
        return;
    }

    print_prefix(entry, options);
    if (options.long_format) {
        print_long_entry(entry, options, state);
    } else {
        std::cout << marked_name(entry, options) << '\n';
    }
}

std::vector<std::string> display_names(const std::vector<Entry> &entries,
                                       const Options &options)
{
    std::vector<std::string> names;
    names.reserve(entries.size());
    for (const Entry &entry : entries) {
        names.push_back(entry_prefix(entry, options) +
                        marked_name(entry, options));
    }
    return names;
}

void print_columns(const std::vector<std::string> &names, bool across)
{
    if (names.empty()) {
        return;
    }

    const int width = terminal_width();
    int columns = static_cast<int>(names.size());
    std::vector<int> widths;
    int rows = 0;

    for (; columns > 1; --columns) {
        rows = static_cast<int>((names.size() + columns - 1) / columns);
        const int actual_columns =
            across ? columns
                   : static_cast<int>((names.size() +
                                       static_cast<std::size_t>(rows) - 1) /
                                      static_cast<std::size_t>(rows));
        widths.assign(static_cast<std::size_t>(actual_columns), 0);
        for (std::size_t i = 0; i < names.size(); ++i) {
            const int column =
                across ? static_cast<int>(i % static_cast<std::size_t>(columns))
                       : static_cast<int>(i / static_cast<std::size_t>(rows));
            widths[static_cast<std::size_t>(column)] =
                std::max(widths[static_cast<std::size_t>(column)],
                         display_width(names[i]));
        }
        int needed = 0;
        for (int column = 0; column < actual_columns; ++column) {
            needed += widths[static_cast<std::size_t>(column)];
            if (column + 1 < actual_columns) {
                needed += 2;
            }
        }
        if (needed <= width) {
            columns = actual_columns;
            break;
        }
    }

    rows = static_cast<int>((names.size() + columns - 1) / columns);
    widths.assign(static_cast<std::size_t>(columns), 0);
    for (std::size_t i = 0; i < names.size(); ++i) {
        const int column =
            across ? static_cast<int>(i % static_cast<std::size_t>(columns))
                   : static_cast<int>(i / static_cast<std::size_t>(rows));
        widths[static_cast<std::size_t>(column)] =
            std::max(widths[static_cast<std::size_t>(column)],
                     display_width(names[i]));
    }

    for (int row = 0; row < rows; ++row) {
        bool first = true;
        for (int column = 0; column < columns; ++column) {
            const std::size_t index =
                across ? static_cast<std::size_t>(row * columns + column)
                       : static_cast<std::size_t>(column * rows + row);
            if (index >= names.size()) {
                continue;
            }
            if (!first) {
                std::cout << std::string(
                    static_cast<std::size_t>(
                        widths[static_cast<std::size_t>(column - 1)] -
                        display_width(names[across
                                               ? static_cast<std::size_t>(
                                                     row * columns + column - 1)
                                               : static_cast<std::size_t>(
                                                     (column - 1) * rows + row)]) +
                        2),
                    ' ');
            }
            std::cout << names[index];
            first = false;
        }
        std::cout << '\n';
    }
}

void print_comma_list(const std::vector<std::string> &names)
{
    const int width = terminal_width();
    int current_width = 0;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i != 0) {
            const bool wrap =
                current_width + 2 + display_width(names[i]) > width;
            std::cout << (wrap ? ",\n" : ", ");
            current_width = wrap ? 0 : current_width + 2;
        }
        std::cout << names[i];
        current_width += display_width(names[i]);
    }
    std::cout << '\n';
}

} // namespace

void print_entries(const std::vector<Entry> &entries, const Options &options,
                   State &state)
{
    if (entries.empty()) {
        return;
    }

    if (options.long_format || options.layout == Layout::Lines) {
        for (const Entry &entry : entries) {
            print_entry(entry, options, state);
        }
        return;
    }

    const std::vector<std::string> names = display_names(entries, options);
    if (options.layout == Layout::Comma) {
        print_comma_list(names);
    } else {
        print_columns(names, options.layout == Layout::Across);
    }
}

void print_total(const std::vector<Entry> &entries, const Options &options)
{
    if (!(options.long_format || options.blocks)) {
        return;
    }
    std::uintmax_t total_blocks = 0;
    for (const Entry &entry : entries) {
        if (entry.status_valid && entry.status.st_blocks >= 0) {
            total_blocks += static_cast<std::uintmax_t>(entry.status.st_blocks);
        }
    }
    const std::uintmax_t total =
        options.kilobytes ? (total_blocks + 1U) / 2U : total_blocks;
    std::cout << "total " << total << '\n';
}

} // namespace anu::ls
