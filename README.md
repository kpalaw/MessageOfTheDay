# Message of the Day Technical Assessment

A client/server implementation of a persistent Message of the Day service.

The server maintains a singleton textual message that remote clients can read, update, or use to request server shutdown.



## Build

Install dependencies on Ubuntu/Debian:

```bash
sudo apt update
sudo apt install -y build-essential cmake libboost-system-dev
```

Build:

```bash
mkdir build
cd build
cmake ..
make -j
```

## Run Server

From the build directory:

```bash
./motd-server 5555 ../motd.txt ../access.log
```

Arguments:

```text
motd-server <port> <message-file> <log-file>
```

Example:

```bash
./motd-server 5555 ../motd.txt ../access.log
```

## Run Client

Read:

```bash
./motd-client 127.0.0.1 5555 read
```

Write:

```bash
./motd-client 127.0.0.1 5555 write "Welcome to the system"
```

Shutdown:

```bash
./motd-client 127.0.0.1 5555 shutdown
```

## Run Test Scripts

See [test.md](./docs/test.md) for details of the test suite.

From the tests directory:

```bash
./test_motd.sh
```

```bash
./test_write.sh
```

## Files

```text
README.md
test.md
thead.md
protocol.md
CMakeLists.txt
src/
  main_server.cpp
  main_client.cpp
  MessageStore.hpp
  MessageStore.cpp
  Logger.hpp
  Logger.cpp
  Session.hpp
  Session.cpp
tests/
  test_motd.sh
  test_write.sh
examples/
  sample-motd.txt
  sample-access.log
```

## Protocol

Each command is sent as a line-based request.

See [protocol.md](./docs/protocol.md) for full protocol details.

### Read

```text
READ
```

Response:

```text
rOK <length>
<message>
```

### Write

```text
WRITE <length>
<message bytes>
```

Response:

```text
wOK
```

### Shutdown

```text
SHUTDOWN
```

Response:

```text
OK Server shutting down
```


## Thread Architecture

See [thread.md](./docs/thread.md) for details of the server threading model.


