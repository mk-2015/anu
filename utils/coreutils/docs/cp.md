# `cp`

[`Coreutils README`](../README.md)

Copy files or directory trees. Regular files and symbolic links are supported;
special files such as FIFOs and device nodes are rejected.

## Synopsis

```text
cp [-fip] [-Rr] [-H|-L|-P] [--] source target
cp [-fip] [-Rr] [-H|-L|-P] [--] source... directory
```

## POSIX options

- `-f`: Retry a failed destination open after removing the destination.
- `-i`: Prompt before overwriting an existing file.
- `-p`: Preserve ownership, mode, and timestamps.
- `-R`, `-r`: Copy directories recursively.
- `-H`, `-L`, `-P`: Follow command-line symbolic links, follow all symbolic
  links, or copy symbolic links themselves. In recursive mode the default
  preserves symbolic links; for non-recursive file copies the default follows
  a symbolic-link source.

## GNU-style extensions

- `-n`: Do not overwrite existing files.
- `-u`: Copy only if the source is newer than the destination.
- `-v`: Report each copy.
- `--force`, `--interactive`, `--no-clobber`, `--update`, `--preserve`,
  `--recursive`, `--verbose`, `--help`, `--version`: Long-option forms.

New files use source permissions modified by the current umask. `--` ends
option processing. Multiple sources require a destination directory.

## Examples

```sh
cp file file.copy
cp -i file existing-file
cp -R directory directory.copy
cp -p source destination
```

See the [POSIX `cp` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/cp.html).
