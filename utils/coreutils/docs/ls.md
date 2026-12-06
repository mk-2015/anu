# `ls`

[`Coreutils README`](../README.md)

List directory contents or information about files. With no operands, `ls`
lists the current directory. Output names are sorted using the active locale
unless `-f` is specified.

## Synopsis

```text
ls [-ikqrs] [-glno] [-A|-a] [-C|-m|-x|-1] [-F|-p] [-H|-L] \
   [-R|-d] [-S|-f|-t] [-c|-u] [--] [file...]
```

The options in the synopsis are POSIX single-character options; `--` ends
option processing. This implementation also accepts GNU-compatible `-X`,
which sorts by extension and is not part of POSIX/SUS. The default output is
one entry per line.

## Options

- `-A`: Include hidden entries except `.` and `..`; `-a` includes those too.
- `-C`, `-x`, `-m`, `-1`: Select down-column, across-column, comma-separated,
  or one-entry-per-line output.
- `-F`, `-p`: Append file-type marks, or append `/` only to directories.
- `-H`, `-L`: Follow command-line symbolic links, or all symbolic links.
- `-R`: Recursively list subdirectories. `-d` lists directory operands
  themselves instead.
- `-S`, `-t`, `-f`: Sort by size, time, or directory order.
- `-r`: Reverse sorted output.
- `-X`: Sort by filename extension (GNU-compatible, non-POSIX extension).
- `-Y directory`: Also list the named directory alongside the normal operands
  (ANU extension; may be repeated).
- `-l`, `-g`, `-n`, `-o`: Select long format; `-g` omits the owner, `-o` omits
  the group, and `-n` uses numeric IDs.
- `-i`: Include inode numbers.
- `-s`: Include allocated block counts; `-k` selects 1024-byte units.
- `-c`, `-u`: Use status-change or access time for sorting and long output.
- `-q`: Display non-printable filename characters as `?`.

The `COLUMNS` environment variable sets the width used by `-C`, `-x`, and `-m`.
No `--long-option` aliases or implicit help option are provided.

## Examples

```sh
ls -la
ls -l /usr/bin
ls -R .
```

See the [POSIX `ls` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/ls.html).
