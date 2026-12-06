# `cat`

[`Coreutils README`](../README.md)

Concatenate files and write their contents to standard output. With no file
operands, or for each `-` operand, `cat` reads standard input. Input bytes are
preserved unless a display extension is selected.

## Synopsis

```text
cat [-u] [-n] [-b] [-s] [-v] [-E] [-T] [-e] [-t] [-A] [-B] [--] [file...]
```

`-u` is the POSIX option and requests unbuffered output. The other options
below are common extensions, not required by POSIX.

## Options

- `-n`: Number every output line.
- `-b`: Number non-empty lines; takes precedence over `-n`.
- `-s`: Squeeze repeated empty lines into one.
- `-v`: Display non-printing characters using caret and `M-` notation.
- `-E`: Display `$` before each newline.
- `-T`: Display tab characters as `^I`.
- `-e`: Equivalent to `-vE`.
- `-t`: Equivalent to `-vT`.
- `-A`: Equivalent to `-vET`.
- `-B`: Write non-printing bytes (except carriage return, newline, tab,
  backspace, bell, form feed, and escape) and bytes `0x7f` through `0xff` as
  lowercase `<0xXX>` escapes. Printable ASCII is unchanged. This ANU extension
  takes precedence over `-v` and `-T` for escaped/preserved bytes.

Options can be grouped, for example `-nA`. Use `--` before a filename that
begins with `-`.

## Examples

```sh
cat file1 file2
cat -n file
cat -A -- -filename
printf '\\377~zABC\\n' | cat -B
printf 'input\\n' | cat -u
```

See the [POSIX `cat` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cat.html).
