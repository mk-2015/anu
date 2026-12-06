#include "printf.hpp"

#include <cerrno>
#include <cinttypes>
#include <climits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <type_traits>
#include <vector>

namespace anu::printf_util {
namespace {

constexpr std::size_t max_field_size = 1'000'000;

struct Conversion {
    std::string flags;
    std::string width;
    std::string precision;
    bool has_precision = false;
    std::string length;
    char type = '\0';
};

void diagnostic(const std::string &message)
{
    std::fprintf(stderr, "printf: %s\n", message.c_str());
}

bool write_bytes(const void *data, std::size_t size)
{
    return size == 0 || std::fwrite(data, 1, size, stdout) == size;
}

bool write_byte(unsigned char byte)
{
    return std::putchar(static_cast<int>(byte)) != EOF;
}

bool write_format_escape(const std::string &format, std::size_t &index)
{
    if (index + 1 >= format.size()) {
        return write_byte('\\');
    }

    const char escaped = format[index + 1];
    unsigned char value = 0;
    switch (escaped) {
    case '\\':
        value = '\\';
        break;
    case 'a':
        value = '\a';
        break;
    case 'b':
        value = '\b';
        break;
    case 'f':
        value = '\f';
        break;
    case 'n':
        value = '\n';
        break;
    case 'r':
        value = '\r';
        break;
    case 't':
        value = '\t';
        break;
    case 'v':
        value = '\v';
        break;
    default:
        if (escaped < '0' || escaped > '7') {
            ++index;
            return write_byte('\\') && write_byte(
                static_cast<unsigned char>(escaped));
        }
        value = 0;
        for (std::size_t digits = 0;
             digits < 3 && index + 1 < format.size() &&
             format[index + 1] >= '0' && format[index + 1] <= '7';
             ++digits) {
            value = static_cast<unsigned char>(
                value * 8 + static_cast<unsigned char>(format[index + 1] - '0'));
            ++index;
        }
        return write_byte(value);
    }

    ++index;
    return write_byte(value);
}

bool parse_field(const std::string &format, std::size_t &index,
                 std::string &digits)
{
    while (index < format.size() && format[index] >= '0' &&
           format[index] <= '9') {
        if (digits.size() >= 7) {
            diagnostic("field width or precision is too large");
            return false;
        }
        digits.push_back(format[index++]);
    }
    if (!digits.empty() && std::strtoull(digits.c_str(), nullptr, 10) >
                               max_field_size) {
        diagnostic("field width or precision is too large");
        return false;
    }
    return true;
}

bool parse_conversion(const std::string &format, std::size_t &index,
                      Conversion &conversion)
{
    while (index < format.size() &&
           std::strchr("-+ #0", format[index]) != nullptr) {
        conversion.flags.push_back(format[index++]);
    }
    if (!parse_field(format, index, conversion.width)) {
        return false;
    }
    if (index < format.size() && format[index] == '.') {
        conversion.has_precision = true;
        ++index;
        if (!parse_field(format, index, conversion.precision)) {
            return false;
        }
    }

    if (index + 1 < format.size() &&
        (format.compare(index, 2, "hh") == 0 ||
         format.compare(index, 2, "ll") == 0)) {
        conversion.length = format.substr(index, 2);
        index += 2;
    } else if (index < format.size() &&
               std::strchr("hljztL", format[index]) != nullptr) {
        conversion.length.push_back(format[index++]);
    }

    if (index >= format.size()) {
        diagnostic("incomplete conversion specification");
        return false;
    }
    conversion.type = format[index++];
    if (conversion.type == '%') {
        if (!conversion.flags.empty() || !conversion.width.empty() ||
            conversion.has_precision || !conversion.length.empty()) {
            diagnostic("invalid percent conversion");
            return false;
        }
        return true;
    }

    if (std::strchr("diouxXcsb", conversion.type) == nullptr) {
        diagnostic(std::string("unsupported conversion '") +
                   conversion.type + "'");
        return false;
    }
    if ((conversion.type == 'c' || conversion.type == 's' ||
         conversion.type == 'b') &&
        !conversion.length.empty()) {
        diagnostic("length modifier is invalid for this conversion");
        return false;
    }
    if (conversion.length == "L") {
        diagnostic("unsupported length modifier 'L'");
        return false;
    }
    return true;
}

bool parse_character_value(const std::string &argument, long long &value)
{
    if (argument.size() < 2 ||
        (argument[0] != '\'' && argument[0] != '"')) {
        return false;
    }

    std::mbstate_t state {};
    wchar_t character = 0;
    const std::size_t length =
        std::mbrtowc(&character, argument.data() + 1, argument.size() - 1,
                     &state);
    if (length == static_cast<std::size_t>(-1) ||
        length == static_cast<std::size_t>(-2) || length == 0) {
        return false;
    }
    value = static_cast<long long>(character);
    return true;
}

long long parse_signed(const std::string &argument, bool &had_error)
{
    long long character_value = 0;
    if (!argument.empty() &&
        (argument[0] == '\'' || argument[0] == '"')) {
        if (parse_character_value(argument, character_value)) {
            return character_value;
        }
        diagnostic("invalid character constant: " + argument);
        had_error = true;
        return 0;
    }

    errno = 0;
    char *end = nullptr;
    const long long value = std::strtoll(argument.c_str(), &end, 0);
    if (end == argument.c_str()) {
        diagnostic("expected numeric value: " + argument);
        had_error = true;
        return 0;
    }
    if (errno == ERANGE) {
        diagnostic("arithmetic overflow: " + argument);
        had_error = true;
    } else if (*end != '\0') {
        diagnostic("not completely converted: " + argument);
        had_error = true;
    }
    return value;
}

unsigned long long parse_unsigned(const std::string &argument,
                                  bool &had_error)
{
    long long character_value = 0;
    if (!argument.empty() &&
        (argument[0] == '\'' || argument[0] == '"')) {
        if (parse_character_value(argument, character_value)) {
            return static_cast<unsigned long long>(character_value);
        }
        diagnostic("invalid character constant: " + argument);
        had_error = true;
        return 0;
    }

    errno = 0;
    char *end = nullptr;
    const unsigned long long value = std::strtoull(argument.c_str(), &end, 0);
    if (end == argument.c_str()) {
        diagnostic("expected numeric value: " + argument);
        had_error = true;
        return 0;
    }
    if (errno == ERANGE) {
        diagnostic("arithmetic overflow: " + argument);
        had_error = true;
    } else if (*end != '\0') {
        diagnostic("not completely converted: " + argument);
        had_error = true;
    }
    return value;
}

std::string normalized_format(const Conversion &conversion)
{
    std::string result = "%";
    result += conversion.flags;
    result += conversion.width;
    if (conversion.has_precision) {
        result.push_back('.');
        result += conversion.precision;
    }
    result += "ll";
    result.push_back(conversion.type);
    return result;
}

bool print_signed(const Conversion &conversion, long long value)
{
    if (conversion.length.empty()) {
        value = static_cast<int>(value);
    } else if (conversion.length == "hh") {
        value = static_cast<signed char>(value);
    } else if (conversion.length == "h") {
        value = static_cast<short>(value);
    } else if (conversion.length == "l") {
        value = static_cast<long>(value);
    } else if (conversion.length == "j") {
        value = static_cast<std::intmax_t>(value);
    } else if (conversion.length == "z") {
        value = static_cast<std::make_signed_t<std::size_t>>(value);
    } else if (conversion.length == "t") {
        value = static_cast<std::ptrdiff_t>(value);
    }

    const std::string format = normalized_format(conversion);
    const int size = std::snprintf(nullptr, 0, format.c_str(), value);
    if (size < 0 || static_cast<std::size_t>(size) > max_field_size) {
        diagnostic("formatted output is too large");
        return false;
    }
    std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
    if (std::snprintf(buffer.data(), buffer.size(), format.c_str(), value) !=
        size) {
        diagnostic("failed to format numeric value");
        return false;
    }
    return write_bytes(buffer.data(), static_cast<std::size_t>(size));
}

bool print_unsigned(const Conversion &conversion, unsigned long long value)
{
    if (conversion.length.empty()) {
        value = static_cast<unsigned int>(value);
    } else if (conversion.length == "hh") {
        value = static_cast<unsigned char>(value);
    } else if (conversion.length == "h") {
        value = static_cast<unsigned short>(value);
    } else if (conversion.length == "l") {
        value = static_cast<unsigned long>(value);
    } else if (conversion.length == "j") {
        value = static_cast<std::uintmax_t>(value);
    } else if (conversion.length == "z") {
        value = static_cast<std::size_t>(value);
    } else if (conversion.length == "t") {
        using UnsignedPtrdiff = std::make_unsigned_t<std::ptrdiff_t>;
        value = static_cast<UnsignedPtrdiff>(value);
    }

    const std::string format = normalized_format(conversion);
    const int size = std::snprintf(nullptr, 0, format.c_str(), value);
    if (size < 0 || static_cast<std::size_t>(size) > max_field_size) {
        diagnostic("formatted output is too large");
        return false;
    }
    std::vector<char> buffer(static_cast<std::size_t>(size) + 1);
    if (std::snprintf(buffer.data(), buffer.size(), format.c_str(), value) !=
        size) {
        diagnostic("failed to format numeric value");
        return false;
    }
    return write_bytes(buffer.data(), static_cast<std::size_t>(size));
}

bool append_b_byte(std::vector<unsigned char> &output, unsigned char byte,
                   const Conversion &conversion)
{
    if (conversion.has_precision &&
        output.size() >=
            static_cast<std::size_t>(
                std::strtoull(conversion.precision.c_str(), nullptr, 10))) {
        return false;
    }
    output.push_back(byte);
    return true;
}

void expand_b_argument(const std::string &argument,
                       const Conversion &conversion,
                       std::vector<unsigned char> &output, bool &stop)
{
    for (std::size_t i = 0; i < argument.size();) {
        if (conversion.has_precision &&
            output.size() >=
                static_cast<std::size_t>(std::strtoull(
                    conversion.precision.c_str(), nullptr, 10))) {
            break;
        }

        unsigned char byte = static_cast<unsigned char>(argument[i++]);
        if (byte == '\\' && i < argument.size()) {
            const char escaped = argument[i++];
            switch (escaped) {
            case 'c':
                stop = true;
                return;
            case '\\':
                byte = '\\';
                break;
            case 'a':
                byte = '\a';
                break;
            case 'b':
                byte = '\b';
                break;
            case 'f':
                byte = '\f';
                break;
            case 'n':
                byte = '\n';
                break;
            case 'r':
                byte = '\r';
                break;
            case 't':
                byte = '\t';
                break;
            case 'v':
                byte = '\v';
                break;
            case '0': {
                byte = 0;
                for (int digits = 0;
                     digits < 3 && i < argument.size() &&
                     argument[i] >= '0' && argument[i] <= '7';
                     ++digits, ++i) {
                    byte = static_cast<unsigned char>(
                        byte * 8 + static_cast<unsigned char>(argument[i] - '0'));
                }
                break;
            }
            default:
                if (escaped >= '1' && escaped <= '7') {
                    byte = static_cast<unsigned char>(escaped - '0');
                    for (int digits = 1;
                         digits < 3 && i < argument.size() &&
                         argument[i] >= '0' && argument[i] <= '7';
                         ++digits, ++i) {
                        byte = static_cast<unsigned char>(
                            byte * 8 +
                            static_cast<unsigned char>(argument[i] - '0'));
                    }
                    break;
                }
                if (!append_b_byte(output, '\\', conversion)) {
                    break;
                }
                byte = static_cast<unsigned char>(escaped);
                break;
            }
        }
        if (!append_b_byte(output, byte, conversion)) {
            break;
        }
    }
}

bool print_string_value(const Conversion &conversion,
                        const std::vector<unsigned char> &value)
{
    std::size_t length = value.size();
    if (conversion.has_precision) {
        length = std::min(
            length, static_cast<std::size_t>(
                        std::strtoull(conversion.precision.c_str(), nullptr, 10)));
    }
    const std::size_t width =
        conversion.width.empty()
            ? 0
            : static_cast<std::size_t>(
                  std::strtoull(conversion.width.c_str(), nullptr, 10));
    const std::size_t padding = width > length ? width - length : 0;
    const bool left = conversion.flags.find('-') != std::string::npos;
    constexpr char spaces[] =
        "                                                                ";
    auto write_padding = [&]() {
        std::size_t remaining = padding;
        while (remaining > 0) {
            const std::size_t count = std::min(remaining, sizeof(spaces) - 1);
            if (!write_bytes(spaces, count)) {
                return false;
            }
            remaining -= count;
        }
        return true;
    };

    if (!left && !write_padding()) {
        return false;
    }
    if (!write_bytes(value.data(), length)) {
        return false;
    }
    return left ? write_padding() : true;
}

bool render_conversion(const Conversion &conversion, const std::string &argument,
                      bool has_argument, bool &had_error, bool &stop)
{
    if (conversion.type == '%') {
        return write_byte('%');
    }
    if (conversion.type == 'd' || conversion.type == 'i') {
        const long long value =
            has_argument ? parse_signed(argument, had_error) : 0;
        return print_signed(conversion, value);
    }
    if (conversion.type == 'o' || conversion.type == 'u' ||
        conversion.type == 'x' || conversion.type == 'X') {
        const unsigned long long value =
            has_argument ? parse_unsigned(argument, had_error) : 0;
        return print_unsigned(conversion, value);
    }

    std::vector<unsigned char> value;
    if (has_argument) {
        if (conversion.type == 'b') {
            expand_b_argument(argument, conversion, value, stop);
        } else if (conversion.type == 'c') {
            if (!argument.empty()) {
                value.push_back(static_cast<unsigned char>(argument[0]));
            }
        } else {
            value.assign(argument.begin(), argument.end());
        }
    }
    return print_string_value(conversion, value);
}

} // namespace

bool execute(const std::string &format, const std::vector<std::string> &arguments,
             bool &had_error)
{
    std::size_t argument_index = 0;
    bool stop = false;

    do {
        bool consumed_argument = false;
        for (std::size_t i = 0; i < format.size() && !stop;) {
            if (format[i] == '\\') {
                if (!write_format_escape(format, i)) {
                    return false;
                }
                ++i;
                continue;
            }
            if (format[i] != '%') {
                if (!write_byte(static_cast<unsigned char>(format[i++]))) {
                    return false;
                }
                continue;
            }

            ++i;
            if (i < format.size() && format[i] == '%') {
                if (!write_byte('%')) {
                    return false;
                }
                ++i;
                continue;
            }

            Conversion conversion;
            if (!parse_conversion(format, i, conversion)) {
                had_error = true;
                return false;
            }

            const bool has_argument = argument_index < arguments.size();
            const std::string empty;
            const std::string &argument =
                has_argument ? arguments[argument_index] : empty;
            if (has_argument && conversion.type != '%') {
                ++argument_index;
                consumed_argument = true;
            }
            if (!render_conversion(conversion, argument, has_argument,
                                   had_error, stop)) {
                return false;
            }
        }

        if (stop || argument_index >= arguments.size() ||
            !consumed_argument) {
            break;
        }
    } while (true);

    return true;
}

} // namespace anu::printf_util
