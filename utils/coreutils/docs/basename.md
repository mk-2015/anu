# `basename`

[`Coreutils README`](../README.md)

Print the final component of a pathname, optionally removing a matching suffix.
This is a lexical operation; it does not check whether the path exists.

## Synopsis

```text
basename [--] string [suffix]
```

Trailing slashes are removed before selecting the final component. A suffix is
removed only when it matches the end of that component and is not the whole
component. An all-slash pathname produces `/`; an empty string produces an
empty line. This implementation preserves `//` as its implementation-defined
result for that special pathname.

## Examples

```sh
basename /usr/bin/sort
# sort

basename -- /usr/src/cmd/cat.c .c
# cat
```

See the [SUS `basename` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/basename.html).
