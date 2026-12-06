#include <algorithm>
#include <cerrno>
#include <clocale>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <inttypes.h>
#include <limits>
#include <string>
#include <sys/types.h>
#include <vector>

namespace {

struct Options {
    bool explicit_options = false;
    bool lines = false;
    bool words = false;
    bool bytes = false;
    bool characters = false;
    bool max_line_length = false;
};

struct Counts {
    std::uintmax_t lines = 0;
    std::uintmax_t words = 0;
    std::uintmax_t bytes = 0;
    std::uintmax_t characters = 0;
    std::uintmax_t max_line_length = 0;
};

void diagnostic(const std::string &message)
{
    std::fprintf(stderr, "wc: %s\n", message.c_str());
}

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
                options.explicit_options = true;
                switch (argument[j]) {
                case 'c':
                    options.bytes = true;
                    options.characters = false;
                    break;
                case 'm':
                    options.characters = true;
                    options.bytes = false;
                    break;
                case 'l':
                    options.lines = true;
                    break;
                case 'w':
                    options.words = true;
                    break;
                case 'L':
                    options.max_line_length = true;
                    break;
                default: {
                    char message[64];
                    std::snprintf(message, sizeof(message),
                                  "invalid option -- '%c'", argument[j]);
                    diagnostic(message);
                    return false;
                }
                }
            }
        } else {
            options_ended = true;
            files.push_back(argument);
        }
    }

    if (!options.explicit_options) {
        options.lines = true;
        options.words = true;
        options.bytes = true;
    }
    return true;
}

void add_count(std::uintmax_t &count, std::uintmax_t amount, bool &failed,
               bool &overflow_reported)
{
    if (std::numeric_limits<std::uintmax_t>::max() - count < amount) {
        count = std::numeric_limits<std::uintmax_t>::max();
        failed = true;
        if (!overflow_reported) {
            diagnostic("count overflow");
            overflow_reported = true;
        }
    } else {
        count += amount;
    }
}

void count_character(wchar_t character, Counts &counts, bool count_characters,
                     bool count_words, bool count_max_line_length,
                     std::uintmax_t &current_line_width, bool &in_word,
                     bool &failed, bool &overflow_reported)
{
    if (count_characters) {
        add_count(counts.characters, 1, failed, overflow_reported);
    }
    if (count_max_line_length) {
        if (character == L'\n') {
            counts.max_line_length =
                std::max(counts.max_line_length, current_line_width);
            current_line_width = 0;
        } else if (character == L'\t') {
            const std::uintmax_t tab_width =
                8 - (current_line_width % 8);
            add_count(current_line_width, tab_width, failed,
                      overflow_reported);
        } else {
            const int width = ::wcwidth(character);
            add_count(current_line_width,
                      static_cast<std::uintmax_t>(width < 0 ? 0 : width),
                      failed, overflow_reported);
        }
    }

    if (!count_words) {
        return;
    }
    if (std::iswspace(static_cast<wint_t>(character)) != 0) {
        in_word = false;
    } else if (!in_word) {
        add_count(counts.words, 1, failed, overflow_reported);
        in_word = true;
    }
}

void count_invalid_characters(std::size_t count, Counts &counts,
                              bool count_words, bool &in_word, bool &failed,
                              bool &overflow_reported)
{
    if (count_words && count > 0 && !in_word) {
        add_count(counts.words, 1, failed, overflow_reported);
        in_word = true;
    }
}

void count_character_byte(unsigned char byte, std::mbstate_t &state,
                          std::size_t &incomplete_bytes, Counts &counts,
                          bool count_characters, bool count_words,
                          bool count_max_line_length,
                          std::uintmax_t &current_line_width, bool &in_word,
                          bool &failed,
                          bool &overflow_reported)
{
    for (;;) {
        wchar_t character = 0;
        const char input = static_cast<char>(byte);
        const std::size_t result = std::mbrtowc(&character, &input, 1, &state);
        if (result == static_cast<std::size_t>(-2)) {
            ++incomplete_bytes;
            return;
        }
        if (result == static_cast<std::size_t>(-1)) {
            const std::size_t invalid_count = incomplete_bytes;
            incomplete_bytes = 0;
            state = {};
            if (invalid_count != 0) {
                count_invalid_characters(invalid_count, counts,
                                         count_words, in_word, failed,
                                         overflow_reported);
                continue;
            }
            count_invalid_characters(1, counts, count_words, in_word, failed,
                                     overflow_reported);
            return;
        }

        incomplete_bytes = 0;
        count_character(character, counts, count_characters, count_words,
                        count_max_line_length, current_line_width, in_word,
                        failed, overflow_reported);
        return;
    }
}

Counts count_stream(FILE *input, const Options &options, bool &failed)
{
    Counts counts;
    constexpr std::size_t buffer_size = 64 * 1024;
    unsigned char buffer[buffer_size];
    std::mbstate_t conversion_state {};
    std::size_t incomplete_bytes = 0;
    std::uintmax_t current_line_width = 0;
    bool in_word = false;
    bool overflow_reported = false;
    const bool count_characters = options.characters;
    const bool count_words = options.words;

    for (;;) {
        const std::size_t bytes = std::fread(buffer, 1, sizeof(buffer), input);
        if (options.bytes) {
            add_count(counts.bytes, static_cast<std::uintmax_t>(bytes), failed,
                      overflow_reported);
        }

        for (std::size_t i = 0; i < bytes; ++i) {
            const unsigned char byte = buffer[i];
            if (options.lines && byte == '\n') {
                add_count(counts.lines, 1, failed, overflow_reported);
            }
            if (count_characters || count_words || options.max_line_length) {
                count_character_byte(byte, conversion_state, incomplete_bytes,
                                     counts, count_characters, count_words,
                                     options.max_line_length,
                                     current_line_width, in_word, failed,
                                     overflow_reported);
            }
        }

        if (bytes < sizeof(buffer)) {
            if (std::ferror(input)) {
                const int error = errno == 0 ? EIO : errno;
                diagnostic(std::string("read error: ") +
                           std::strerror(error));
                failed = true;
            }
            break;
        }
    }

    if (incomplete_bytes != 0) {
        count_invalid_characters(incomplete_bytes, counts, count_words,
                                 in_word, failed,
                                 overflow_reported);
    }
    counts.max_line_length =
        std::max(counts.max_line_length, current_line_width);
    return counts;
}

void add_counts(Counts &total, const Counts &counts, const Options &options,
                bool &failed, bool &overflow_reported)
{
    if (options.lines) {
        add_count(total.lines, counts.lines, failed, overflow_reported);
    }
    if (options.words) {
        add_count(total.words, counts.words, failed, overflow_reported);
    }
    if (options.bytes) {
        add_count(total.bytes, counts.bytes, failed, overflow_reported);
    }
    if (options.characters) {
        add_count(total.characters, counts.characters, failed,
                  overflow_reported);
    }
    if (options.max_line_length) {
        total.max_line_length =
            std::max(total.max_line_length, counts.max_line_length);
    }
}

bool print_counts(const Counts &counts, const Options &options,
                  const std::string *name)
{
    bool first = true;
    auto print_value = [&first](std::uintmax_t value) {
        if (!first && std::putchar(' ') == EOF) {
            return false;
        }
        first = false;
        return std::printf("%" PRIuMAX, value) >= 0;
    };

    if (options.lines && !print_value(counts.lines)) {
        return false;
    }
    if (options.words && !print_value(counts.words)) {
        return false;
    }
    if (options.characters && !print_value(counts.characters)) {
        return false;
    }
    if (options.bytes && !print_value(counts.bytes)) {
        return false;
    }
    if (options.max_line_length && !print_value(counts.max_line_length)) {
        return false;
    }
    if (name != nullptr) {
        if (!first && std::putchar(' ') == EOF) {
            return false;
        }
        if (std::fputs(name->c_str(), stdout) == EOF) {
            return false;
        }
    }
    return std::putchar('\n') != EOF;
}

} // namespace

int main(int argc, char **argv)
{
    std::setlocale(LC_ALL, "");

    Options options;
    std::vector<std::string> files;
    if (!parse_options(argc, argv, options, files)) {
        return 1;
    }
    const bool implicit_stdin = files.empty();
    if (implicit_stdin) {
        files.emplace_back("-");
    }

    bool failed = false;
    bool overflow_reported = false;
    Counts total;
    for (const std::string &path : files) {
        FILE *input = stdin;
        if (path != "-") {
            input = std::fopen(path.c_str(), "rb");
            if (input == nullptr) {
                std::fprintf(stderr, "wc: %s: %s\n", path.c_str(),
                             std::strerror(errno));
                failed = true;
                continue;
            }
        }

        const Counts counts = count_stream(input, options, failed);
        if (input != stdin && std::fclose(input) == EOF) {
            std::fprintf(stderr, "wc: %s: %s\n", path.c_str(),
                         std::strerror(errno));
            failed = true;
        }

        const std::string *name = implicit_stdin ? nullptr : &path;
        if (!print_counts(counts, options, name)) {
            std::fputs("wc: write error\n", stderr);
            failed = true;
        }
        add_counts(total, counts, options, failed, overflow_reported);
    }

    if (files.size() > 1) {
        const std::string total_name = "total";
        if (!print_counts(total, options, &total_name)) {
            std::fputs("wc: write error\n", stderr);
            failed = true;
        }
    }
    if (std::fflush(stdout) == EOF) {
        std::fputs("wc: write error\n", stderr);
        failed = true;
    }
    return failed ? 1 : 0;
}
