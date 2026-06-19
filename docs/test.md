## Test Scripts

Two shell scripts are provided to validate server functionality and concurrency behaviour.

### Before Running Tests

Start the server before executing any test scripts.

Example:

```bash
./motd-server 5555 ../motd.txt ../access.log
```

The above command starts the server on port `5555`, using `../motd.txt` for message persistence and `../access.log` for access logging.

Both test scripts (`test_motd.sh` and `test_write.sh`) assume the following default connection settings:

```bash
HOST=127.0.0.1
PORT=5555
```

Before running the tests, ensure that the `HOST` and `PORT` variables in the scripts match the actual server configuration.

If the server is started on a different host or port, update the corresponding values in both test scripts accordingly.


### test_motd.sh

This script performs functional, concurrency, error-handling, and shutdown tests.



Run:

```bash
cd tests
./test_motd.sh
```

Covered scenarios:

| Test    | Description                                        |
| ------- | -------------------------------------------------- |
| Test 0  | Verify that the server is reachable                |
| Test 1  | Read current message                               |
| Test 2  | Write a simple message                             |
| Test 3  | Read after write                                   |
| Test 4  | Overwrite existing message                         |
| Test 5  | Write and read an empty message                    |
| Test 6  | Write and read a large message (10,000 characters) |
| Test 7  | Special character handling                         |
| Test 8  | Concurrent writes from multiple clients            |
| Test 9  | Concurrent reads from multiple clients             |
| Test 10 | Persistence verification                           |
| Test 11 | High-volume concurrent reads (100 clients)         |
| Test 12 | Mixed concurrent read/write workload               |
| Test 13 | Invalid client operation                           |
| Test 14 | Missing WRITE message                              |
| Test 15 | Connection attempt to an invalid port              |
| Test 16 | Unknown protocol command using netcat              |
| Test 17 | Server shutdown command                            |

### Negative Tests

Tests 13–16 intentionally exercise invalid behaviour.

Examples include:

* Unsupported client operation
* Missing WRITE payload
* Invalid destination port
* Unknown protocol command

The server is expected to reject these requests gracefully without crashing.

Depending on the scenario, the server log may contain entries similar to:

```text
ERROR detail="read_until: End of file"
```

This behaviour is expected when a client disconnects before completing a valid request.

---

### test_write.sh

This script is used to generate heavy write traffic and validate graceful shutdown behaviour.

Run:

```bash
cd tests
./test_write.sh
```

The script launches 10,000 concurrent write requests:

```text
writer-1
writer-2
...
writer-10000
```

while the server is running.

During execution, press:

```text
Ctrl+C
```

in the server terminal to test:

* SIGINT handling
* Graceful shutdown
* Worker thread cleanup
* In-flight request completion
* Message file persistence
* Log file consistency

Expected behaviour:

* Server stops accepting new connections.
* Active worker threads finish processing queued requests.
* MOTD message file remains valid.
* Access log remains readable and consistent.
* Server exits cleanly without crashing.



