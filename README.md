# Network Diagnostic Tool

A lightweight network diagnostic utility written in C for Linux and Android (Termux).

## Features
- Internet Connectivity Checker (`ping` against `DEFAULT_HOST`, default `1.1.1.1`)
- DNS Lookup (IPv4 and IPv6 via `getaddrinfo`)
- Network Latency Testing (4 ICMP echo requests)
- Network Interface Information (IPv4/IPv6 addresses and `UP`/`DOWN` status)
- Interactive Menu System with strict input validation

## Requirements
- Linux or Android with Termux
- C11 compiler (`gcc` or `clang`)
- `make` (optional, for using the Makefile)
- `ping` utility in `PATH` (e.g., `iputils-ping` on Debian/Ubuntu or `inetutils` on Termux)
- Internet connection for connectivity, latency, and external DNS tests

## Installation

```sh
git clone https://github.com/battlegamelover-design/Network-Diagnostic-Tool.git
cd Network-Diagnostic-Tool
```

## Compilation

Using `make` (uses `cc` by default; override with `CC=clang` or `CC=gcc`):

```sh
make
```

Or compile directly:

```sh
clang -std=c11 -Wall -Wextra -Wpedantic network_diagnostic.c -o network_diagnostic
# or
gcc -std=c11 -Wall -Wextra -Wpedantic network_diagnostic.c -o network_diagnostic
```

To override the default ping target at compile time:

```sh
make CFLAGS="-std=c11 -Wall -Wextra -Wpedantic -O2 -DDEFAULT_HOST=\\\"8.8.8.8\\\""
```

## Execution

```sh
./network_diagnostic
```

## Testing

Run the offline smoke tests:

```sh
make test
```

## License
MIT License — see [LICENSE](LICENSE).

## Disclaimer
For educational purposes and authorized network diagnostics only.

## Developer
[battlegamelover-design](https://github.com/battlegamelover-design)
