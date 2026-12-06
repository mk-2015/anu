# `sync`

[`Coreutils README`](../README.md)

Synchronize cached writes to persistent storage. With no file operands, sync
requests synchronization of all filesystems. With file operands, it opens and
synchronizes each specified file.

## Synopsis

```text
sync [-d | -f] [--] [file ...]
```

By default, each operand is synchronized with `fsync()`. On Linux, `-d` /
`--data` uses `fdatasync()` for each operand and requires at least one file.
`-f` / `--file-system` uses `syncfs()` for each operand's containing filesystem;
without file operands it synchronizes all filesystems. These options cannot be
combined. `-h` / `--help` displays usage information. The `-d` and `-f` options
are Linux-specific.

Exits with status `0` on success and nonzero if parsing or synchronization
fails. Processing continues for remaining files after an individual file
failure.

## Examples

```sh
sync
sync output.dat
sync --file-system output.dat
```

See the platform's [`sync(2)` documentation](https://man7.org/linux/man-pages/man2/sync.2.html).
