#include <cstdio>
#include <cstddef>
#include <locale.h>
#include <string>

namespace {

bool is_octal_digit(char c)
{
    return c >= '0' && c <= '7';
}

bool append_operand(std::string &output, const char *operand)
{
    for (std::size_t i = 0; operand[i] != '\0';) {
        if (operand[i] != '\\') {
            output.push_back(operand[i++]);
            continue;
        }

        const char escaped = operand[i + 1];
        if (escaped == '\0') {
            output.push_back('\\');
            ++i;
            continue;
        }

        switch (escaped) {
        case 'a':
            output.push_back('\a');
            i += 2;
            break;
        case 'b':
            output.push_back('\b');
            i += 2;
            break;
        case 'c':
            return false;
        case 'f':
            output.push_back('\f');
            i += 2;
            break;
        case 'n':
            output.push_back('\n');
            i += 2;
            break;
        case 'r':
            output.push_back('\r');
            i += 2;
            break;
        case 't':
            output.push_back('\t');
            i += 2;
            break;
        case 'v':
            output.push_back('\v');
            i += 2;
            break;
        case '\\':
            output.push_back('\\');
            i += 2;
            break;
        case '0': {
            unsigned int value = 0;
            std::size_t digits = 0;
            while (digits < 3 && is_octal_digit(operand[i + 2 + digits])) {
                value = value * 8 + static_cast<unsigned int>(
                    operand[i + 2 + digits] - '0');
                ++digits;
            }
            output.push_back(static_cast<char>(value & 0xff));
            i += 2 + digits;
            break;
        }
        default:
            output.push_back('\\');
            output.push_back(escaped);
            i += 2;
            break;
        }
    }

    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "");

    std::string output;
    bool append_newline = true;
    int first_operand = 1;
    while (first_operand < argc &&
           std::string(argv[first_operand]) == "-n") {
        append_newline = false;
        ++first_operand;
    }

    bool has_output_operand = false;
    for (int i = first_operand; i < argc; ++i) {
        if (has_output_operand) {
            output.push_back(' ');
        }
        has_output_operand = true;
        if (!append_operand(output, argv[i])) {
            append_newline = false;
            break;
        }
    }

    if (append_newline) {
        output.push_back('\n');
    }

    if (std::fwrite(output.data(), 1, output.size(), stdout) != output.size() ||
        std::fflush(stdout) == EOF) {
        std::fputs("echo: failed to write to standard output\n", stderr);
        return 1;
    }

    return 0;
}
