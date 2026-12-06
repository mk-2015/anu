# `echo`

[`Coreutils README`](../README.md)

Write operands to standard output separated by single spaces, followed by a
newline unless `-n` is given. With no operands, write a newline unless `-n`
is given. This implementation follows the XSI behavior: it interprets the
specified backslash escapes, including `\c` to stop output and suppress the
final newline.

## Synopsis

```text
echo [-n]... [string ...]
```

`-n` is a GNU-compatible extension that suppresses the final newline. Repeated
leading `-n` operands are accepted. `--` and other option-looking strings are
ordinary operands. Recognized escapes include `\a`, `\b`, `\c`, `\f`, `\n`,
`\r`, `\t`, `\v`, `\\`, and `\0` followed by up to three octal digits. Unknown
escape sequences are written unchanged.

## Examples

```sh
echo hello world
# hello world

echo 'line one\nline two'
# line one
# line two

echo 'no newline\c ignored'
# no newline
```

See the [SUS `echo` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/echo.html).
