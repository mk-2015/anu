# `printf`

[`Coreutils README`](../README.md)

Write formatted output to standard output. The format is reused as needed to
consume all arguments. This implementation supports integer, string, byte
string, and character conversions; POSIX does not require floating-point
conversions, and they are not implemented here.

## Synopsis

```text
printf format [argument...]
```

Supported conversions are `%d`, `%i`, `%o`, `%u`, `%x`, `%X`, `%c`, `%s`,
`%b`, and `%%`. Integer conversions support flags, numeric field widths and
precisions, and `hh`, `h`, `l`, `ll`, `j`, `z`, and `t` length modifiers.
Arguments to integer conversions use C-style decimal, octal, or hexadecimal
integer notation. A leading single or double quote selects the following
character's value.

The format supports `\\`, `\a`, `\b`, `\f`, `\n`, `\r`, `\t`, `\v`, and one-to
three-digit octal escapes. `%b` interprets those escapes in its argument,
accepts POSIX `\0` followed by up to three octal digits (and also `\ddd` as a
convenience extension), and recognizes `\c` to stop output immediately.

## Examples

```sh
printf '%s\n' 'Hello, world!'
printf '%04x\n' 126
printf '%b' 'byte: \377\n'
printf '\176\172ABC\n'
```

See the [POSIX `printf` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/printf.html).
