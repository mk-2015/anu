# `mkdir`

[`Coreutils README`](../README.md)

Create directories.

## Synopsis

```text
mkdir [-p] [-m mode] [--] directory...
```

## POSIX options

- `-m mode`: Set permission bits. Octal modes and common symbolic modes such as
  `u=rwx,go=rx` are supported.
- `-p`: Create missing parent directories; do not fail if a directory already
  exists.

## GNU-style extensions

- `-v`: Report each directory created.
- `--parents`, `--verbose`, `--mode=MODE`, `--help`, `--version`: Long options.

Without `-m`, newly created directories use mode `0777` modified by the process
umask. With `-p`, intermediate directories are created with owner write and
search permission so that nested creation can proceed.

## Examples

```sh
mkdir new-directory
mkdir -p project/src/include
mkdir -m 750 private-directory
mkdir -v -p logs/archive
```

See the [POSIX `mkdir` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mkdir.html).
