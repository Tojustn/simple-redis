# Benchmarks

## Slow client: does one client that stops reading freeze everyone else?

**Setup.** Alice asks for a 50 MB value at 2 seconds and doesn't read the reply for 5 seconds. Meanwhile Bob sends 1,000 small `GET`s per second for 10 seconds. A second run without Alice (4 seconds) shows normal latency.

**How latency is measured.** Bob's requests are due on a fixed schedule, and each one is timed from when it was *due*. If he only timed requests after sending them, the freeze would count as one slow request and the p99 would hide it (coordinated omission).

### Before: `poll` with blocking sockets (`c23dbff`)

| Run | Scenario | p50 | p99 | Max | Over 10 ms |
|---|---|---|---|---|---|
| 1 | without Alice | 0.045 ms | 0.123 ms | 0.553 ms | 0 / 4,000 |
| 1 | with Alice | 145 ms | 4,909 ms | 5,004 ms | 5,138 / 10,000 |
| 2 | without Alice | 0.046 ms | 0.125 ms | 2.708 ms | 0 / 4,000 |
| 2 | with Alice | 122 ms | 4,907 ms | 5,002 ms | 5,114 / 10,000 |
| 3 | without Alice | 0.051 ms | 3.606 ms | 12.695 ms | 9 / 4,000 |
| 3 | with Alice | 129 ms | 4,910 ms | 5,004 ms | 5,166 / 10,000 |

Bob's worst request takes as long as Alice stalls. The server is stuck in a blocking `send` to her, so it can't serve anyone else.

The percentiles with Alice depend on how long she stalls compared to the whole run (5 of 10 seconds here), so only compare them with runs that use the same settings.

### After: non-blocking sockets and write buffers

Same script, settings and machine.

| Run | Scenario | p50 | p99 | Max | Over 10 ms |
|---|---|---|---|---|---|
| 1 | without Alice | 0.055 ms | 0.105 ms | 1.759 ms | 0 / 4,000 |
| 1 | with Alice | 0.054 ms | 0.105 ms | 13.760 ms | 6 / 10,000 |
| 2 | without Alice | 0.053 ms | 0.125 ms | 1.735 ms | 0 / 4,000 |
| 2 | with Alice | 0.055 ms | 0.102 ms | 13.279 ms | 5 / 10,000 |
| 3 | without Alice | 0.055 ms | 0.102 ms | 0.837 ms | 0 / 4,000 |
| 3 | with Alice | 0.057 ms | 0.103 ms | 12.151 ms | 5 / 10,000 |

Bob's worst request drops from about 5,000 ms to 12 to 14 ms, and his p50 and p99 are the same with or without Alice.

A 12 to 14 ms pause remains in every run with Alice. The likely cause is the server copying her 50 MB value to build the reply, which still happens on the one thread, but this hasn't been profiled.

### Run it

```sh
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build-release
python3 bench/slow_client.py build-release/simple_redis_server
```

Takes about 45 seconds and needs port 6379 free. Measured on an Apple M5, macOS 27.3, with client and server on the same machine.
