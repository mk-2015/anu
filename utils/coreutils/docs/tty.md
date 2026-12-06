# `tty`

[`Coreutils README`](../README.md)

Report whether standard input is connected to a terminal. The utility examines
standard input but does not read from it.

## Synopsis

```text
tty [--]
```

With terminal input, prints the terminal pathname and exits with status `0`.
Otherwise, prints `not a tty` and exits with status `1`. An error produces a
diagnostic on standard error and a status greater than `1`. No options or
operands are supported; `--` may be used as the end-of-options delimiter.

## Examples

```sh
tty
tty < /dev/null
```

See the [SUS `tty` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/tty.html).
