#include "ls.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <string_view>

namespace anu::ls {
namespace {

int collate(const std::string &left, const std::string &right)
{
    const int result = std::strcoll(left.c_str(), right.c_str());
    if (result != 0) {
        return result;
    }
    return std::strcmp(left.c_str(), right.c_str());
}

std::string_view extension(const std::string &name)
{
    const std::size_t slash = name.find_last_of('/');
    const std::size_t component_start =
        slash == std::string::npos ? 0 : slash + 1;
    const std::size_t dot = name.find_last_of('.');
    if (dot == std::string::npos || dot < component_start) {
        return {};
    }
    return std::string_view(name).substr(dot);
}

std::string child_path(const std::string &parent, const std::string &child)
{
    if (parent.empty() || parent == "/") {
        return parent == "/" ? parent + child : child;
    }
    if (parent.back() == '/') {
        return parent + child;
    }
    return parent + "/" + child;
}

} // namespace

void report_path_error(const std::string &path, int error)
{
    std::fprintf(stderr, "ls: cannot access '%s': %s\n", path.c_str(),
                 std::strerror(error));
}

Entry inspect_entry(const std::string &path, const std::string &name,
                    bool command_line_operand, const Options &options,
                    State &state)
{
    Entry entry;
    entry.path = path;
    entry.name = name;

    if (lstat(path.c_str(), &entry.link_status) == -1) {
        report_path_error(path, errno);
        state.failed = true;
        return entry;
    }

    entry.link_status_valid = true;
    entry.is_symlink = S_ISLNK(entry.link_status.st_mode);
    const bool explicit_follow =
        entry.is_symlink &&
        (options.follow == FollowLinks::All ||
         (command_line_operand &&
          options.follow == FollowLinks::CommandLine));
    const bool follow_directory_operand =
        entry.is_symlink && command_line_operand &&
        options.follow == FollowLinks::Default && !options.directory &&
        !options.classify && !options.long_format;

    if (explicit_follow) {
        if (stat(path.c_str(), &entry.status) == -1) {
            report_path_error(path, errno);
            state.failed = true;
            entry.status = entry.link_status;
        } else {
            entry.followed = true;
        }
    } else {
        entry.status = entry.link_status;
        if (follow_directory_operand) {
            struct stat target_status {};
            if (stat(path.c_str(), &target_status) == 0 &&
                S_ISDIR(target_status.st_mode)) {
                entry.status = target_status;
                entry.followed = true;
            }
        }
    }
    entry.status_valid = true;
    return entry;
}

std::time_t selected_time(const Entry &entry, TimeField field)
{
    if (field == TimeField::Changed) {
        return entry.status.st_ctime;
    }
    if (field == TimeField::Accessed) {
        return entry.status.st_atime;
    }
    return entry.status.st_mtime;
}

void sort_entries(std::vector<Entry> &entries, const Options &options)
{
    if (options.sort == SortBy::None || options.force_unsorted) {
        return;
    }

    std::stable_sort(entries.begin(), entries.end(),
                     [&options](const Entry &left, const Entry &right) {
        if ((options.sort == SortBy::Size || options.sort == SortBy::Time) &&
            left.status_valid != right.status_valid) {
            return left.status_valid;
        }
        if (options.sort == SortBy::Size && left.status_valid &&
            right.status_valid &&
            left.status.st_size != right.status.st_size) {
            return left.status.st_size > right.status.st_size;
        }
        if (options.sort == SortBy::Extension) {
            const int extension_order =
                collate(std::string(extension(left.name)),
                        std::string(extension(right.name)));
            if (extension_order != 0) {
                return extension_order < 0;
            }
        }
        if (options.sort == SortBy::Time && left.status_valid &&
            right.status_valid) {
            const std::time_t left_time =
                selected_time(left, options.time_field);
            const std::time_t right_time =
                selected_time(right, options.time_field);
            if (left_time != right_time) {
                return left_time > right_time;
            }
        }
        return collate(left.name, right.name) < 0;
    });

    if (options.reverse) {
        std::reverse(entries.begin(), entries.end());
    }
}

std::vector<Entry> read_directory(const Entry &directory,
                                  const Options &options, State &state,
                                  bool &opened)
{
    std::vector<Entry> entries;
    DIR *handle = opendir(directory.path.c_str());
    if (handle == nullptr) {
        report_path_error(directory.path, errno);
        state.failed = true;
        opened = false;
        return entries;
    }
    opened = true;

    errno = 0;
    while (dirent *item = readdir(handle)) {
        const std::string name(item->d_name);
        const bool dot = name == "." || name == "..";
        if ((!options.all && !options.almost_all &&
             !name.empty() && name[0] == '.') ||
            (options.almost_all && dot)) {
            continue;
        }
        entries.push_back(inspect_entry(child_path(directory.path, name), name,
                                        false, options, state));
        errno = 0;
    }
    if (errno != 0) {
        report_path_error(directory.path, errno);
        state.failed = true;
    }
    if (closedir(handle) == -1) {
        report_path_error(directory.path, errno);
        state.failed = true;
    }

    sort_entries(entries, options);
    return entries;
}

bool is_dot_entry(const Entry &entry)
{
    return entry.name == "." || entry.name == "..";
}

} // namespace anu::ls
