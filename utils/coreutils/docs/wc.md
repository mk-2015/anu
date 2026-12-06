# `wc`

[`Coreutils README`](../README.md)

Count newline characters, words, bytes, or locale characters in input files.
A word is a non-empty sequence of characters separated by locale whitespace.
With no file operands, input is read from standard input. A `-` file operand
also reads standard input.

## Synopsis

```text
wc [-c|-m] [-lw] [-L] [--] [file...]
```

With no options, `wc` reports lines, words, and bytes. If any count option is
specified, only the requested counts are printed. Counts appear in the order
lines, words, characters or bytes, then maximum display width, regardless of
option order. With more than one file operand, a final total line is printed.

## Options

- `-c`: Count bytes.
- `-m`: Count characters according to the active locale instead of bytes.
- `-l`: Count newline characters.
- `-w`: Count words.
- `-L`: Print the maximum display width of any input line (GNU extension).
  Tabs advance to the next 8-column stop; characters use the active locale's
  display widths. Non-printing or invalid multibyte characters contribute no
  display width.

Use `--` before a filename beginning with `-`.

## Examples

```sh
wc file
wc -lw file
wc -mlw file1 file2
printf 'one two\n' | wc -w
```

See the [POSIX `wc` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/wc.html).
