# tcpnet-lib

A modular, high-performance Linux network library based on the Reactor pattern.

## Architecture

```
┌─────────────────────────────────────────┐
│          EventLoop (per-thread)          │
│  ┌───────────┐  ┌────────────────────┐  │
│  │   Poller  │  │  Channel map (fd)  │  │
│  │ (epoll)   │  └────────────────────┘  │
│  └─────┬─────┘                          │
│        │ epoll_wait                     │
│        ▼                                │
│  Channel::handleEvent()                 │
│  └── read/write/error/hup callbacks     │
└─────────────────────────────────────────┘
```

## Modules

| Module | Namespace | Description |
|--------|-----------|-------------|
| `base` | `tcpnet::base` | NonCopyable, Timestamp, logging macros |
| `net` | `tcpnet::net` | Channel, Poller, EventLoop |

## Build

```bash
mkdir build && cd build
cmake ..
make
```

## Example

```bash
./bin/simple_echo        # listens on port 9981
./bin/simple_echo 8080   # listens on port 8080
```

Connect with `nc localhost 9981` and type anything - it will be echoed back.

## Dependencies

- Linux (epoll)
- C++17 compiler (GCC 7+, Clang 5+)
- CMake 3.10+
