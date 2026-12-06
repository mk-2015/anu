#pragma once

#include <ctime>
#include <cstdint>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace anu::ls {

enum class Layout { Lines, Columns, Across, Comma };
enum class SortBy { Name, Extension, Size, Time, None };
enum class FollowLinks { Default, CommandLine, All };
enum class MarkMode { None, Directories, Types };
enum class TimeField { Modified, Changed, Accessed };

struct Options {
    bool all = false;
    bool almost_all = false;
    bool classify = false;
    bool inode = false;
    bool blocks = false;
    bool kilobytes = false;
    bool quote_nonprintable = false;
    bool reverse = false;
    bool recursive = false;
    bool directory = false;
    bool long_format = false;
    bool numeric_ids = false;
    bool show_owner = true;
    bool show_group = true;
    Layout layout = Layout::Lines;
    SortBy sort = SortBy::Name;
    FollowLinks follow = FollowLinks::Default;
    MarkMode marks = MarkMode::None;
    TimeField time_field = TimeField::Modified;
    bool force_unsorted = false;
    std::vector<std::string> additional_directories;
};

struct Entry {
    std::string path;
    std::string name;
    struct stat link_status {};
    struct stat status {};
    bool link_status_valid = false;
    bool status_valid = false;
    bool is_symlink = false;
    bool followed = false;
};

struct State {
    bool failed = false;
    bool wrote_output = false;
};

void diagnostic(const std::string &message);
bool parse_options(int argc, char **argv, Options &options,
                   std::vector<std::string> &operands);
void report_path_error(const std::string &path, int error);
Entry inspect_entry(const std::string &path, const std::string &name,
                    bool command_line_operand, const Options &options,
                    State &state);
std::time_t selected_time(const Entry &entry, TimeField field);
void sort_entries(std::vector<Entry> &entries, const Options &options);
std::vector<Entry> read_directory(const Entry &directory,
                                  const Options &options, State &state,
                                  bool &opened);
bool is_dot_entry(const Entry &entry);
void print_entries(const std::vector<Entry> &entries, const Options &options,
                   State &state);
void print_total(const std::vector<Entry> &entries, const Options &options);
void list_directory(const Entry &directory, const Options &options,
                    State &state, bool header);

} // namespace anu::ls
