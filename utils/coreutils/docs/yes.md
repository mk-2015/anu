# `yes`

[`Coreutils README`](../README.md)

Repeatedly write a line to standard output. With no strings, the line is `y`;
otherwise, strings are joined by single spaces and repeated.

## Synopsis

```text
yes [STRING ...]
```

The command runs until its output is closed or a write fails.

## Examples

```sh
yes
yes 'answer accepted'
yes --help
```
