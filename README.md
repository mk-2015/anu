# WARNING

- ***I am not responsible for damages that occur if production environments are damaged!***
- [Release Notes](./RELEASE.md)

## Dependencies

- **Build requirements**
  - CMake 3.20 or newer
  - GCC/G++ or another compatible C++20 compiler
  - A supported build tool such as GNU Make or Ninja
  - OpenSSL 3.0 or newer for cpp-httplib HTTPS support
- **devutils**
  - [cpp-httplib](https://github.com/yhirose/cpp-httplib)
  - [Boost.Multiprecision](https://www.boost.org/doc/libs/release/libs/multiprecision/)
  - GTK 3 for Linux/BSD desktop dialogs
- **textutils**
  - C++20 standard library
  - POSIX threads and process APIs on Linux/BSD
- **inetin**
  - [cpp-httplib](https://github.com/yhirose/cpp-httplib)
  - [Boost.Asio](https://www.boost.org/doc/libs/release/doc/html/boost_asio.html)
  - [libcurl](https://curl.se/libcurl/)
  - c-ares
  - OpenSSL
- **bintool**
  - OpenSSL
  - [Capstone](https://www.capstone-engine.org/)
  - [LIEF](https://lief-project.github.io/)
- **timex**
  - ICU (`icu-i18n` and `icu-uc`)
  - C++20 standard library
- **pmake**
  - [toml++](https://github.com/marzer/tomlplusplus)
  - [CLI11](https://github.com/CLIUtils/CLI11)

## AllForAll

- An open-source tool library for OS administrators.
- Written in C++ for blazing-fast applications and code readability, welcoming contributors.

## Build & Installation

### Supported Platforms

1. Linux
2. BSD
3. Any UNIX System

### Requirements

- CMake 3.20 or newer
- A C++20 compiler
- Git and an internet connection to fetch cpp-httplib, toml++, and CLI11
- System development packages for the dependencies listed above

### Steps

- if build fails because it cannot detect leif but you installed, run `./lscript.sh`

- **Step 1:** Clone the repository:

```bash
git clone --depth 1 https://github.com/mk-2015/allforall-suite
```
  
- **Step 2:** Configure and build:

```bash
cd allforall-suite
cmake -S . -B build
cmake --build build
```

Disable utility groups with a semicolon-separated list, for example:

```bash
cmake -S . -B build -DOPT_DISABLE="bintool;timex"
```

Run `cmake -S . -B build -DHELP=ON` to print the available utility groups and
configuration options. CMake requires a value after `-D`.

- **Step 3:** Install (optional):

```bash
cmake --install build --prefix /usr/local
```

The build places executables in `build/bin/` and libraries in `build/lib/`.
System dependencies must be installed separately; CMake fetches cpp-httplib,
toml++, and CLI11 into the build directory.

## bintool

- See [bintool docs](./utils//bintool/docs/index.md).

## devutils

- See [devutils docs](./utils//devutils//docs/index.md).

## textutils

- See [textutils docs](./utils/textutils/docs/index.md).

## inetin

- See [inetin docs](./utils/inetin/docs/index.md)

## PMAKE

- See [PMAKE docs](./utils/pmake/docs/index.md)

## TimeX C++ Library

- See [TimeX docs](./utils/timex/README.md)
