#include "ls.hpp"

#include <clocale>
#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char *argv[])
{
    std::setlocale(LC_ALL, "");

    anu::ls::Options options;
    std::vector<std::string> operands;
    if (!anu::ls::parse_options(argc, argv, options, operands)) {
        return 2;
    }
    if (operands.empty()) {
        operands.emplace_back(".");
    }
    operands.insert(operands.end(), options.additional_directories.begin(),
                    options.additional_directories.end());

    anu::ls::State state;
    std::vector<anu::ls::Entry> files;
    std::vector<anu::ls::Entry> directories;
    for (const std::string &operand : operands) {
        anu::ls::Entry entry =
            anu::ls::inspect_entry(operand, operand, true, options, state);
        if (!entry.link_status_valid) {
            continue;
        }
        const bool is_directory =
            !options.directory && entry.status_valid &&
            S_ISDIR(entry.status.st_mode);
        if (is_directory) {
            directories.push_back(std::move(entry));
        } else {
            files.push_back(std::move(entry));
        }
    }

    anu::ls::sort_entries(files, options);
    anu::ls::sort_entries(directories, options);
    anu::ls::print_entries(files, options, state);
    if (!files.empty()) {
        state.wrote_output = true;
    }

    const bool headers = operands.size() > 1 && !directories.empty();
    const bool recursive_headers = options.recursive || headers;
    for (const anu::ls::Entry &directory : directories) {
        anu::ls::list_directory(directory, options, state, recursive_headers);
    }

    std::cout.flush();
    if (!std::cout) {
        std::fputs("ls: failed to write to standard output\n", stderr);
        return 1;
    }
    return state.failed ? 1 : 0;
}
