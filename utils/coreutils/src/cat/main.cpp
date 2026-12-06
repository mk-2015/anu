#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

struct Options {
    bool unbuffered = false;
    bool number_lines = false;
    bool number_nonblank = false;
    bool squeeze_blank = false;
    bool show_nonprinting = false;
    bool show_ends = false;
    bool show_tabs = false;
    bool escape_bytes = false;
};

bool parse_options(int argc, char **argv, Options &options,
                   std::vector<std::string> &files)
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
                case 'u':
                    options.unbuffered = true;
                    break;
                case 'n':
                    options.number_lines = true;
                    break;
                case 'b':
                    options.number_nonblank = true;
                    break;
                case 's':
                    options.squeeze_blank = true;
                    break;
                case 'v':
                    options.show_nonprinting = true;
                    break;
                case 'E':
                    options.show_ends = true;
                    break;
                case 'T':
                    options.show_tabs = true;
                    break;
                case 'e':
                    options.show_nonprinting = true;
                    options.show_ends = true;
                    break;
                case 't':
                    options.show_nonprinting = true;
                    options.show_tabs = true;
                    break;
                case 'A':
                    options.show_nonprinting = true;
                    options.show_ends = true;
                    options.show_tabs = true;
                    break;
                case 'B':
                    options.escape_bytes = true;
                    break;
                default: {
                    std::fprintf(stderr, "cat: invalid option -- '%c'\n",
                                 argument[j]);
                    return false;
                }
                }
            }
        } else {
            options_ended = true;
            files.push_back(argument);
        }
    }

    return true;
}

bool write_byte(unsigned char byte)
{
    return std::putchar(static_cast<int>(byte)) != EOF;
}

bool write_byte_escape(unsigned char byte)
{
    char escaped[7];
    const int length =
        std::snprintf(escaped, sizeof(escaped), "<0x%02x>", byte);
    return length == 6 &&
           std::fwrite(escaped, 1, static_cast<std::size_t>(length), stdout) ==
               static_cast<std::size_t>(length);
}

bool write_number(unsigned long long number)
{
    char buffer[32];
    const int length = std::snprintf(buffer, sizeof(buffer), "%6llu\t", number);
    return length > 0 &&
           std::fwrite(buffer, 1, static_cast<std::size_t>(length), stdout) ==
               static_cast<std::size_t>(length);
}

bool write_visible(unsigned char byte, const Options &options)
{
    if (options.escape_bytes) {
        const bool preserved_control =
            byte == '\r' || byte == '\n' || byte == '\t' || byte == '\b' ||
            byte == '\a' || byte == '\f' || byte == 0x1b;
        if ((byte < 32 || byte >= 127) && !preserved_control) {
            return write_byte_escape(byte);
        }
        if (byte == '\n' && options.show_ends && !write_byte('$')) {
            return false;
        }
        return write_byte(byte);
    }

    if (byte == '\n') {
        if (options.show_ends && !write_byte('$')) {
            return false;
        }
        return write_byte(byte);
    }
    if (byte == '\t' && !options.show_tabs) {
        return write_byte(byte);
    }
    if (byte == '\t' && options.show_tabs) {
        return std::fwrite("^I", 1, 2, stdout) == 2;
    }
    if (!options.show_nonprinting || (byte >= 32 && byte < 127)) {
        return write_byte(byte);
    }
    if (byte == 127) {
        return std::fwrite("^?", 1, 2, stdout) == 2;
    }

    if (byte >= 128) {
        if (std::fwrite("M-", 1, 2, stdout) != 2) {
            return false;
        }
        byte = static_cast<unsigned char>(byte - 128);
        if (byte >= 32 && byte < 127) {
            return write_byte(byte);
        }
        if (byte == 127) {
            return std::fwrite("^?", 1, 2, stdout) == 2;
        }
    }

    const unsigned char notation[] = {'^',
                                      static_cast<unsigned char>(byte + 64)};
    return std::fwrite(notation, 1, sizeof(notation), stdout) ==
           sizeof(notation);
}

struct StreamState {
    unsigned long long line_number = 0;
    bool at_line_start = true;
    bool line_has_content = false;
    bool previous_line_blank = false;
};

bool copy_stream(FILE *input, const std::string &name, const Options &options,
                 StreamState &state, bool &failed)
{
    int value;
    while ((value = std::fgetc(input)) != EOF) {
        const auto byte = static_cast<unsigned char>(value);
        const bool blank_line_byte = byte == '\n' && !state.line_has_content;
        if (options.squeeze_blank && blank_line_byte &&
            state.previous_line_blank) {
            continue;
        }

        if (state.at_line_start) {
            const bool number_this_line =
                options.number_nonblank ? !blank_line_byte
                                        : options.number_lines;
            if (number_this_line) {
                if (!write_number(++state.line_number)) {
                    failed = true;
                    return false;
                }
            }
            state.at_line_start = false;
        }

        if (!write_visible(byte, options)) {
            failed = true;
            return false;
        }

        if (byte == '\n') {
            state.previous_line_blank = !state.line_has_content;
            state.line_has_content = false;
            state.at_line_start = true;
        } else {
            state.line_has_content = true;
            state.previous_line_blank = false;
        }
    }

    if (std::ferror(input)) {
        const int error = errno == 0 ? EIO : errno;
        std::fprintf(stderr, "cat: %s: %s\n", name.c_str(),
                     std::strerror(error));
        failed = true;
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char **argv)
{
    Options options;
    std::vector<std::string> files;
    if (!parse_options(argc, argv, options, files)) {
        return 1;
    }

    if (options.unbuffered && std::setvbuf(stdout, nullptr, _IONBF, 0) != 0) {
        std::fputs("cat: cannot set unbuffered output\n", stderr);
        return 1;
    }

    if (files.empty()) {
        files.emplace_back("-");
    }

    StreamState state;
    bool failed = false;
    for (const std::string &path : files) {
        if (path == "-") {
            if (!copy_stream(stdin, "standard input", options, state, failed)) {
                continue;
            }
            continue;
        }

        FILE *input = std::fopen(path.c_str(), "rb");
        if (input == nullptr) {
            std::fprintf(stderr, "cat: %s: %s\n", path.c_str(),
                         std::strerror(errno));
            failed = true;
            continue;
        }

        copy_stream(input, path, options, state, failed);
        if (std::fclose(input) == EOF) {
            std::fprintf(stderr, "cat: %s: %s\n", path.c_str(),
                         std::strerror(errno));
            failed = true;
        }
    }

    if (std::fflush(stdout) == EOF) {
        std::fputs("cat: write error\n", stderr);
        failed = true;
    }
    return failed ? 1 : 0;
}
