#include "ls.hpp"

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

namespace anu::ls {
namespace {

void list_directory_impl(const Entry &directory, const Options &options,
                         State &state,
                         std::vector<std::pair<dev_t, ino_t>> &ancestors,
                         bool header)
{
    const auto identity =
        std::make_pair(directory.status.st_dev, directory.status.st_ino);
    if (std::find(ancestors.begin(), ancestors.end(), identity) !=
        ancestors.end()) {
        diagnostic("infinite directory loop detected at '" + directory.path +
                   "'");
        state.failed = true;
        return;
    }

    ancestors.push_back(identity);
    if (header) {
        if (state.wrote_output) {
            std::cout << '\n';
        }
        std::cout << directory.path << ":\n";
        state.wrote_output = true;
    }

    bool opened = false;
    const std::vector<Entry> entries =
        read_directory(directory, options, state, opened);
    if (!opened) {
        ancestors.pop_back();
        return;
    }
    print_total(entries, options);
    print_entries(entries, options, state);
    if (!entries.empty() || options.long_format || options.blocks) {
        state.wrote_output = true;
    }

    if (options.recursive && !options.directory) {
        for (const Entry &entry : entries) {
            if (!entry.status_valid || !S_ISDIR(entry.status.st_mode) ||
                is_dot_entry(entry) ||
                (entry.is_symlink && !entry.followed)) {
                continue;
            }
            list_directory_impl(entry, options, state, ancestors, true);
        }
    }
    ancestors.pop_back();
}

} // namespace

void list_directory(const Entry &directory, const Options &options,
                    State &state, bool header)
{
    std::vector<std::pair<dev_t, ino_t>> ancestors;
    list_directory_impl(directory, options, state, ancestors, header);
}

} // namespace anu::ls
