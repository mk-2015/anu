# `dirname`

[`Coreutils README`](../README.md)

Print the directory portion of a pathname. This is a lexical operation; it
does not resolve the path or check whether it exists.

## Synopsis

```text
dirname [--] string
```

If the pathname has no slash, or is empty, the result is `.`. Trailing slashes
are ignored, and an all-slash pathname produces `/`. This implementation
preserves the special leading `//` form where applicable.

## Examples

```sh
dirname /usr/bin/sort
# /usr/bin

dirname sort
# .
```

See the [SUS `dirname` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/dirname.html).
