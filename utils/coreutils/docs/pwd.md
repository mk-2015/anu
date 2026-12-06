# `pwd`

[`Coreutils README`](../README.md)

Print the absolute pathname of the current working directory.

## Synopsis

```text
pwd [-L | -P]
```

By default, `-L` behavior is used: print `PWD` when it is an absolute pathname
for the current directory and contains no `.` or `..` components. Otherwise,
fall back to the physical pathname. `-P` always prints the physical path with
symbolic links resolved. If both options are given, the last one applies.

## Examples

```sh
pwd
pwd -P
```

See the [SUS `pwd` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/pwd.html).
