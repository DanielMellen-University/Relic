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
- `udp.receive_until(socket, timeout_ms)` returns the first datagram that
  arrives within `timeout_ms` milliseconds, as the same map `udp.receive`
  gives, or `none` when the timeout runs out first. The deadline is read
  from the steady clock, so wall-clock changes cannot stretch or shrink the
  wait. A timeout of 0 polls exactly once, like `udp.receive`, and still
  returns a queued zero-byte datagram. A negative, nonfinite or nonnumeric
  timeout fails with an error naming `udp.receive_until`, before the socket
  is touched. While waiting it sleeps about a millisecond between polls.
- `udp.drain(socket, max_count = 64)` returns every datagram already queued
  on the socket, oldest first, up to `max_count` of them, without waiting
  for more. An empty list means nothing was queued. `max_count` must be an
  int from 1.
- `udp.with_socket(address, port, callback)` binds a socket, runs
  `callback(socket)`, and closes the socket when the callback returns or
  fails, then gives back the callback's result. A callback error is raised
  again with its message unchanged, after the socket is closed. If the
  callback closes the socket itself, that is fine. A callback that is not a
  function fails naming `udp.with_socket`, before anything is bound.

Bind to localhost for local tests; UDP itself does not protect against message
loss, duplication, reordering or untrusted senders. The nonblocking receive
works with a tick loop: drain once per tick with `udp.drain`, or wait for
the next packet with `udp.receive_until`. Timer accuracy and sleep
scheduling are OS-dependent.

`ctest --test-dir build -C Release --output-on-failure -R '^udp_'` runs
the native loopback check and the compiled two-program exchange; with the
C++ host enabled it also exercises the tree walker and VM.
