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
  returns a queued zero-byte datagram. A packet that arrives after the
  deadline is not consumed by the expired call; it stays queued for the
  next receive. A negative, nonfinite or nonnumeric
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

Numbered input packets over UDP can arrive dropped, duplicated or
reordered, so a tick receiver should apply each tick only once, hold
out-of-order ticks until the gap before them fills, and report the ticks
that never arrived instead of waiting forever.
`examples/udp_tick_demo.relic` is a runnable sample receiver fed by a
simulated transport that drops tick 3, duplicates tick 5 and delivers
tick 7 before tick 6; it prints the applied ticks, the missing tick and
the duplicates ignored. `tests/net/udp_tick_sim.relic` checks the same
shape with exact assertions, including a reorder-only stream and a stream
where everything is dropped. Over a real socket, feed the receiver the
tick number parsed from each datagram `udp.drain` or `udp.receive_until`
gives, and finish it when the stream ends or a deadline passes.

`ctest --test-dir build -C Release --output-on-failure -R '^udp_'` runs
the native loopback check, the compiled two-program exchange (numbered
packets, an empty datagram and a NUL payload, sender address and port
checked on every packet), and the deadline, with_socket, drain, tick
simulation and tick demo checks. Every network test binds localhost
ephemeral ports only. With the C++ host enabled the same checks also run
on the tree walker and VM.
