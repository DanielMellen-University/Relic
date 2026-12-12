# UDP datagrams

Use `std/udp` for small messages between programs. IPv4 addresses are numeric
strings such as `"127.0.0.1"`; DNS and IPv6 are not included.

- `udp.bind(address, port)` opens a nonblocking socket and returns an opaque
  integer handle. Use port 0 to let the OS choose, then call `udp.port(socket)`.
- `udp.send(socket, address, port, data)` queues one datagram and returns true
  on success, false if it would block. Success does not guarantee delivery.
- `udp.receive(socket)` returns one map with `data`, `address` and `port`, or
  `none` immediately when there is no packet. A zero-byte datagram is still a
  map. Data is a string of bytes, up to 65,507 per datagram, including NULs.
- `udp.close(socket)` frees the socket. A stale or invalid handle raises an
  error. A program can keep 64 sockets open at once; handles are not OS file
  descriptors.

Bind to localhost for local tests; UDP itself does not protect against message
loss, duplication, reordering or untrusted senders. The nonblocking receive
works with a tick loop: use `std/time`'s monotonic `time.clock()` and
`time.since(start)` for deadlines. They report fractional seconds; timer
accuracy and sleep scheduling are OS-dependent.

`ctest --test-dir build -C Release --output-on-failure -R '^udp_'` runs
the native loopback check and the compiled two-program exchange; with the
C++ host enabled it also exercises the tree walker and VM.
