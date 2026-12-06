# `echo`

[`Coreutils README`](../README.md)

Write operands to standard output separated by single spaces, followed by a
newline. With no operands, write only a newline. This implementation follows
the XSI behavior: it interprets the specified backslash escapes, including
`\c` to stop output and suppress the final newline.

## Synopsis

```text
echo [string ...]
```

`echo` supports no options. In particular, `--` and `-n` are ordinary strings,
not option syntax. Recognized escapes include `\a`, `\b`, `\c`, `\f`, `\n`,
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
