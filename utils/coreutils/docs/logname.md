# `logname`

[`Coreutils README`](../README.md)

Write the login name associated with the current login activity to standard
output. The utility uses `getlogin()`; it does not use the `LOGNAME`
environment variable as a substitute.

## Synopsis

```text
logname
```

On success, prints the login name followed by a newline and exits with status
`0`. If the login name cannot be obtained, it writes a diagnostic to standard
error and exits nonzero.

## Example

```sh
name=$(logname)
printf 'Logged in as %s\n' "$name"
```

See the [SUS `logname` specification](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/logname.html).
