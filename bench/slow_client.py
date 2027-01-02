#!/usr/bin/env python3
"""How much does one client that stops reading hurt everyone else?

Alice asks for a large value and doesn't read the reply. Meanwhile Bob sends small
GETs at a fixed rate. Each request is timed from when it was DUE, not from when it
was sent, so requests that pile up during a freeze count as slow (this avoids
"coordinated omission").

Usage: python3 bench/slow_client.py build-release/simple_redis_server
"""
import argparse
import gc
import socket
import subprocess
import threading
import time

HOST, PORT = "127.0.0.1", 6379


def request(*args):
    out = b"*%d\r\n" % len(args)
    for a in args:
        out += b"$%d\r\n%s\r\n" % (len(a), a)
    return out


def connect():
    s = socket.create_connection((HOST, PORT))
    s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    return s


def recv_exact(s, n):
    data = b""
    while len(data) < n:
        chunk = s.recv(n - len(data))
        if not chunk:
            raise ConnectionError("server closed the connection")
        data += chunk
    return data


def alice(opts, start):
    time.sleep(max(0, start + opts.stall_at - time.perf_counter()))
    s = connect()
    s.sendall(request(b"GET", b"big"))
    time.sleep(opts.stall_for)  # never reads
    s.close()


def bob(opts, start, duration):
    s = connect()
    get, expected = request(b"GET", b"small"), b"$5\r\nhello\r\n"
    latencies = []
    for i in range(int(duration * opts.rate)):
        due = start + i / opts.rate
        while time.perf_counter() < due:  # spin: sleep() is too coarse at this rate
            pass
        s.sendall(get)
        assert recv_exact(s, len(expected)) == expected
        latencies.append(time.perf_counter() - due)
    s.close()
    return latencies


def run(opts, with_alice):
    server = subprocess.Popen([opts.server])
    try:
        for _ in range(50):
            try:
                setup = connect()
                break
            except ConnectionRefusedError:
                time.sleep(0.1)
        else:
            raise SystemExit("server did not start")
        if server.poll() is not None:
            raise SystemExit("server exited: is port 6379 already in use?")
        for key, value in ((b"small", b"hello"), (b"big", b"x" * opts.big_mb * 1024 * 1024)):
            setup.sendall(request(b"SET", key, value))
            assert recv_exact(setup, 5) == b"+OK\r\n"
        setup.close()

        gc.disable()
        start = time.perf_counter() + 0.2
        if with_alice:
            threading.Thread(target=alice, args=(opts, start), daemon=True).start()
        latencies = sorted(bob(opts, start, opts.duration if with_alice else opts.baseline_duration))
        gc.enable()
        return latencies
    finally:
        server.terminate()
        server.wait()


def report(name, lat):
    pick = lambda q: lat[min(len(lat) - 1, int(len(lat) * q))] * 1000
    slow = sum(x > 0.010 for x in lat)
    print(f"{name:<12} p50 {pick(.5):9.3f} ms   p99 {pick(.99):9.3f} ms   "
          f"max {lat[-1] * 1000:9.3f} ms   over 10 ms: {slow}/{len(lat)}", flush=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("server", help="path to simple_redis_server (use a Release build)")
    p.add_argument("--runs", type=int, default=3)
    p.add_argument("--duration", type=float, default=10, help="seconds Bob sends for, with Alice")
    p.add_argument("--baseline-duration", type=float, default=4, help="seconds Bob sends for, without Alice")
    p.add_argument("--rate", type=int, default=1000, help="Bob's requests per second")
    p.add_argument("--big-mb", type=int, default=50, help="size of the value Alice asks for")
    p.add_argument("--stall-at", type=float, default=2, help="when Alice asks, in seconds")
    p.add_argument("--stall-for", type=float, default=5, help="seconds Alice doesn't read for")
    opts = p.parse_args()
    for i in range(opts.runs):
        print(f"run {i + 1}")
        report("  no Alice", run(opts, False))
        report("  with Alice", run(opts, True))
