# `rm`

[`Coreutils README`](../README.md)

Remove files or directories. Symbolic links are removed as links and are not
followed during recursive traversal. Recursive removal refuses to remove the
root directory by default.

## Synopsis

```text
rm [-fiRr] [--] file...
```

## POSIX options

- `-f`: Ignore nonexistent operands and never prompt.
- `-i`: Prompt before each removal.
- `-r`, `-R`: Remove directories and their contents recursively.

## GNU-style extensions

- `-d`: Remove empty directories.
- `-I`: Prompt once before removing more than three operands or removing
  recursively.
- `-v`: Report each removed file or directory.
- `--interactive=WHEN`: Set prompting to `always`, `once`, or `never`.
- `--one-file-system`: Do not descend into directories on another filesystem.
- `--preserve-root`: Refuse recursive removal of `/` (the default).
- `--help`, `--version`: Display help or version information.

`--` ends option processing. `rm -f` with no operands succeeds; without `-f`,
at least one operand is required.

## Examples

```sh
rm file
rm -i file
rm -r directory
rm -d empty-directory
```

See the [POSIX `rm` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/rm.html).
