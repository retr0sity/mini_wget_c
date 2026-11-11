# mini_wget_c

A small command-line HTTP downloader written in C, built as an introductory networking exercise and developed further as a practical exploration of TCP sockets and HTTP.

The program opens a TCP connection to a web server, sends an HTTP/1.1 `GET` request, reads the response, and saves the response body to a local file. It uses POSIX socket APIs directly rather than a networking library such as libcurl.

## Features

- IPv4 hostname resolution and TCP socket communication
- HTTP/1.1 `GET` requests with optional custom ports
- Buffered downloads with dynamic memory allocation
- Binary-safe file output
- Basic support for HTTP 301, 302, 303, 307, and 308 redirects (absolute HTTP URLs and root-relative paths)
- Socket timeouts and basic error handling

## Requirements

- Linux or another compatible POSIX environment
- C compiler and `make`

## Build

```bash
make
```

## Usage

```bash
./mini_wget_c http://example.com/ index.html
```

The second argument is optional. When omitted, the downloaded content is saved as `received_page`.

```bash
./mini_wget_c http://example.com/
```

To remove compiled files:

```bash
make clean
```

## Limitations

This is a learning project, **not a replacement for GNU Wget**.

- HTTP only: HTTPS/TLS is not implemented.
- IPv4 only (`gethostbyname`); IPv6 is not supported.
- URLs must include a `/` after the hostname, e.g. `http://example.com/`.
- Does not decode chunked transfer encoding; such responses are rejected.
- Supports only HTTP `200 OK` downloads and a limited set of redirects.
- Relative redirects without a leading `/` are not supported.
- No authentication, proxy support, or automatic filename selection.

## What I learned

This project gave me practice with socket programming in C, DNS resolution, constructing HTTP requests, parsing response headers, working with dynamically allocated buffers, and writing network data to files.

## Acknowledgments

The project began from an introductory networking exercise. The original starter files credit **Jiazi Yi (École Polytechnique)** and **Pierre Pfister (Cisco Systems)**; those notices are preserved in the C sources and headers. The implementation was completed and subsequently cleaned up and extended for this repository.
