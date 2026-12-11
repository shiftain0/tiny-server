# tiny-server



C HTTP Socket Server (se.c)
===========================

A single-file C HTTP server supporting IPv4 and IPv6 sockets, serving files
from the current working directory using sendfile() inside a continuous accept
loop.

Requirements
------------
- Linux environment (uses sendfile() from <sys/sendfile.h>)
- gcc (C compiler)

Build
-----
Compile se.c into an executable named se:

  gcc -Wall -Wextra se.c -o se

Usage
-----
Run the server with the IP mode (ipv4 or ipv6), a placeholder argument, and
the port number:

  ./se <ipv4|ipv6> <unused> <port>

Examples:
  ./se ipv4 x 8080
  ./se ipv6 x 8080

Note: Ports below 1024 (such as 80) typically require root privileges (sudo).

Testing Requests
----------------
Place a test file (such as index.html) in the same directory where you run
./se, then send a request from another terminal or browser:

  curl -i http://127.0.0.1:8080/index.html
  curl -i http://[::1]:8080/index.html
  curl -i http://127.0.0.1:8080/

Requesting / defaults to index.html. Press Ctrl + C to stop the server.

How It Works
------------
1. main()      : Checks arguments and port range, initializes IPv4 or IPv6,
                 binds and listens on the server socket, and runs a for (;;)
                 loop to serve clients one by one.
2. ipv4()/ipv6(): Creates a SOCK_STREAM socket (AF_INET or AF_INET6) and fills
                 a shared struct sockaddr_storage (addr) and socklen_t
                 (addr_len) through typed pointers.
3. binds()     : Binds the server socket to addr using addr_len.
4. lisen()     : Calls listen() and accept(), returning a connected client_fd.
5. requests()  : Reads incoming data into request via recv() and adds a null
                 terminator ('\0').
6. file()      : Parses the requested path from GET ..., opens the file, sends
                 an HTTP/1.1 200 OK header with Content-Length, streams file
                 bytes with sendfile(), and closes the file descriptor.

Current Limitations
-------------------
- Sequential handling: Handles one client per loop iteration and closes
  client_fd after each request.
- Path handling: Strips a leading '/' and defaults empty paths to index.html,
  without path-traversal checks (..) or 404 / 400 status responses.
