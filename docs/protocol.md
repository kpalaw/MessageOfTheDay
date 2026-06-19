## Protocol Design and Assumptions

### Design Goals

The protocol was intentionally designed to be simple, human-readable, and easy to test manually. Since the assessment only requires a single shared Message of the Day (MOTD), a lightweight text-based protocol was considered sufficient.

The design prioritises:

* Simplicity
* Readability
* Ease of debugging
* Ease of testing using standard tools such as `nc` and shell scripts

---

### Protocol Overview

The server uses a TCP request/response protocol.

Each client connection performs a single operation:

1. Connect to the server.
2. Send a command.
3. Receive a response.
4. Disconnect.

Supported commands:

```text
READ
WRITE <message>
SHUTDOWN
```

Examples:

```text
READ
```

```text
WRITE Hello World
```

```text
SHUTDOWN
```

Unknown commands result in:

```text
ERROR Unknown command
```

---

### Response Format

The READ response uses a length-prefixed format:

```text
rOK <size>\n<message>
```

Example:

```text
rOK 11
Hello World
```

The message length is transmitted explicitly because TCP is a byte-stream protocol and does not preserve application message boundaries.

WRITE responses:

```text
wOK
```

SHUTDOWN responses:

```text
OK Server shutting down
```

---

### Assumptions

The following assumptions were made during implementation.

#### Single Shared Message

The requirement refers to a "singleton textual message".

This was interpreted as:

> A single shared message maintained by the server and visible to all connected clients.

It was not interpreted as requiring the Singleton design pattern.

---

#### One Request per Connection

Each client connection performs exactly one operation.

This simplifies protocol handling, error recovery, and resource management.

For the purposes of this assessment, connection reuse was considered unnecessary.

---

#### Message Size

The specification states that the message length is unprescribed.

The implementation therefore supports arbitrary message sizes limited only by available system memory and storage.

The test suite includes messages significantly larger than typical MOTD usage.

---

#### Newline Handling

The protocol uses newline-delimited commands:

```text
READ\n
WRITE <message>\n
SHUTDOWN\n
```

As a result, the current implementation assumes that a WRITE message does not contain embedded newline characters.

This trade-off was made to keep the protocol simple and human-readable.

A future enhancement would be to use length-prefixed framing for WRITE operations.

---

#### Concurrency Model

The server maintains a single shared message.

Multiple clients may access the message concurrently.

The implementation uses:

* Thread pool workers
* Shared reader locks (`std::shared_mutex`)
* Exclusive writer access for updates

This allows multiple concurrent reads while ensuring message consistency during writes.

---

#### Persistence

The message is persisted immediately on every successful WRITE operation.

The implementation uses a temporary file followed by atomic file replacement:

```text
message.txt.tmp
    ↓
rename()
    ↓
message.txt
```

This reduces the risk of leaving a partially written message file after an unexpected termination.

---

#### Logging

All client access is logged.

The access log records:

* Timestamp
* Client IP address
* Access type
* Modification details (where applicable)

The implementation favours auditability and troubleshooting over log minimisation.

As a result, malformed requests and unexpected client disconnects may also appear in the log.

---

