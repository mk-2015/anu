#include "ls.hpp"

#include <cstdio>
#include <cstring>

namespace anu::ls {

void diagnostic(const std::string &message)
{
    std::fprintf(stderr, "ls: %s\n", message.c_str());
}

bool parse_options(int argc, char **argv, Options &options,
                   std::vector<std::string> &operands)
{
    bool options_ended = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (!options_ended && argument == "--") {
            options_ended = true;
            continue;
        }

        if (!options_ended && argument.size() > 1 && argument[0] == '-') {
            for (std::size_t j = 1; j < argument.size(); ++j) {
                switch (argument[j]) {
                case 'A':
                    options.almost_all = true;
                    options.all = false;
                    break;
                case 'a':
                    options.all = true;
                    options.almost_all = false;
                    break;
                case 'C':
                    options.layout = Layout::Columns;
                    options.long_format = false;
                    break;
                case 'F':
                    options.marks = MarkMode::Types;
                    options.classify = true;
                    break;
                case 'H':
                    options.follow = FollowLinks::CommandLine;
                    break;
                case 'L':
                    options.follow = FollowLinks::All;
                    break;
                case 'R':
                    options.recursive = true;
                    break;
                case 'S':
                    options.sort = SortBy::Size;
                    break;
                case 'X':
                    options.sort = SortBy::Extension;
                    break;
                case 'Y':
                    if (j + 1 < argument.size()) {
                        diagnostic("option -Y requires a separate argument");
                        return false;
                    }
                    if (i + 1 >= argc) {
                        diagnostic("option -Y requires an argument");
                        return false;
                    }
                    options.additional_directories.emplace_back(argv[++i]);
                    break;
                case 'c':
                    options.time_field = TimeField::Changed;
                    break;
                case 'd':
                    options.directory = true;
                    break;
                case 'f':
                    options.force_unsorted = true;
                    options.sort = SortBy::None;
                    options.all = true;
                    options.almost_all = false;
                    break;
                case 'g':
                    options.long_format = true;
                    options.show_owner = false;
                    options.layout = Layout::Lines;
                    break;
                case 'i':
                    options.inode = true;
                    break;
                case 'k':
                    options.kilobytes = true;
                    break;
                case 'l':
                    options.long_format = true;
                    options.layout = Layout::Lines;
                    break;
                case 'm':
                    options.layout = Layout::Comma;
                    options.long_format = false;
                    break;
                case 'n':
                    options.long_format = true;
                    options.numeric_ids = true;
                    options.layout = Layout::Lines;
                    break;
                case 'o':
                    options.long_format = true;
                    options.show_group = false;
                    options.layout = Layout::Lines;
                    break;
                case 'p':
                    options.marks = MarkMode::Directories;
                    options.classify = true;
                    break;
                case 'q':
                    options.quote_nonprintable = true;
                    break;
                case 'r':
                    options.reverse = true;
                    break;
                case 's':
                    options.blocks = true;
                    break;
                case 't':
                    options.sort = SortBy::Time;
                    break;
                case 'u':
                    options.time_field = TimeField::Accessed;
                    break;
                case 'x':
                    options.layout = Layout::Across;
                    options.long_format = false;
                    break;
                case '1':
                    options.layout = Layout::Lines;
                    break;
                default: {
                    char text[64];
                    std::snprintf(text, sizeof(text), "invalid option -- '%c'",
                                  argument[j]);
                    diagnostic(text);
                    return false;
                }
                }
            }
        } else {
            options_ended = true;
            operands.push_back(argument);
        }
    }

    if (options.force_unsorted) {
        options.sort = SortBy::None;
        options.reverse = false;
    }
    return true;
}

} // namespace anu::ls
