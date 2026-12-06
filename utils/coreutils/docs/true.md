# `true`

[`Coreutils README`](../README.md)

Return a successful exit status without producing output.

## Synopsis

```text
true
```

There are no options or operands. The implementation exits with status `0`
and writes nothing to standard output or standard error.

## Example

Run a command repeatedly while it succeeds:

```sh
while true; do
    command
done
```

See the [SUS `true` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/true.html).
