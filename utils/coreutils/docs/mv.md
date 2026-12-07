# `mv`

[`Coreutils README`](../README.md)

Move files and directories. Moves on the same filesystem use `rename`; moves
across filesystems copy the hierarchy and remove the source after a successful
copy.

## Synopsis

```text
mv [-if] [--] source target
mv [-if] [--] source... directory
```

## POSIX options

- `-f`: Do not prompt before overwriting; cancels a previous `-i`.
- `-i`: Prompt before overwriting; cancels a previous `-f`.

## GNU-style extensions

- `-n`: Do not overwrite an existing destination.
- `-u`: Move only if the source is newer than the destination.
- `-v`: Report each move.
- `-T`: Treat the target as a file, not a directory.
- `-t directory`: Move all sources into the named directory.
- `--force`, `--interactive`, `--no-clobber`, `--update`, `--verbose`,
  `--no-target-directory`, `--target-directory`, `--help`, `--version`: Long
  options.

If a destination exists, the default behavior is to replace it unless it is
unwritable and standard input is a terminal, in which case `mv` prompts.
Cross-filesystem moves preserve file modes and timestamps on a best-effort
basis. Regular files, directories, symbolic links, and FIFOs are supported in
that fallback; other special files are rejected.

## Examples

```sh
mv old-name new-name
mv -i file existing-file
mv directory /tmp/
mv -t destination-dir file1 file2
```

See the [POSIX `mv` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/mv.html).
