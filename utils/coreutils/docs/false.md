# `false`

[`Coreutils README`](../README.md)

Return an unsuccessful exit status without producing output.

## Synopsis

```text
false
```

There are no options or operands. The implementation exits with status `1`
and writes nothing to standard output or standard error.

## Example

Use `false` as a command that always fails in a conditional:

```sh
if false; then
    echo "This is not printed"
fi
```

See the [SUS `false` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/false.html).
