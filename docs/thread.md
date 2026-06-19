## Thread Model

The server uses a fixed-size worker thread pool.

The main thread is responsible for accepting incoming TCP connections. Accepted sockets are placed into a protected queue. Worker threads wait on a condition variable, take sockets from the queue, and process each client request.

### Overview

```text
Client connections
        |
        v
 TCP acceptor  (main thread)
        |
        v
 socket queue  (mutex + condition_variable)
        |
        v
 worker thread pool
        |
        v
 Session::run()
```

### Main Thread

The main thread performs the following tasks:

1. Creates the TCP acceptor.
2. Accepts incoming client connections.
3. Pushes accepted sockets into the shared queue.
4. Notifies one waiting worker thread.
5. Watches for shutdown requests.

The acceptor is configured as non-blocking so that the main loop can periodically check for shutdown conditions.

### Worker Threads

A fixed number of worker threads are created when the server starts.

Each worker repeatedly:

1. Waits for a socket to become available in the queue.
2. Removes one socket from the queue.
3. Creates a `Session` object.
4. Processes one client command.
5. Returns to the queue for the next socket.

This avoids creating one thread per client and gives the server predictable resource usage under concurrent load.

### Synchronisation

The server uses separate synchronisation mechanisms for different shared resources.

#### Socket Queue

The socket queue is protected using:

```cpp
std::mutex queue_mutex;
std::condition_variable queue_cv;
```

This ensures that sockets are safely passed from the acceptor thread to worker threads.

#### Message Store

The Message of the Day is protected using:

```cpp
std::shared_mutex
```

This allows multiple concurrent readers while still requiring exclusive access for writes.

#### Write Transaction

A separate transaction mutex is used to keep message persistence and access logging consistent during write operations:

```cpp
std::mutex write_transaction_mutex;
```

This ensures that a write to the message file and the corresponding log entry are treated as one logical operation.

### Shutdown Behaviour

The server supports shutdown through:

* Client protocol command: `SHUTDOWN`
* Operating system signals: `SIGINT` and `SIGTERM`

When shutdown is requested:

1. The server stops accepting new connections.
2. Worker threads continue processing queued sockets.
3. A stop flag is set for the worker pool.
4. All worker threads are notified.
5. The main thread joins all worker threads.
6. The server exits cleanly.

This prevents worker threads from being detached or abandoned during shutdown.

### Design Rationale

A fixed-size worker thread pool was chosen instead of detached per-client threads.

Benefits:

* Predictable resource usage
* Controlled shutdown
* Easier reasoning about thread lifetime
* Better behaviour under high connection counts
* Simpler implementation than a fully asynchronous server

### Limitations

This is still a blocking session model. Each worker thread handles one client connection at a time.

For this assessment, this is acceptable because each client performs a short request/response operation.

For a production system with many long-lived connections, a fully asynchronous Boost.Asio design would be more scalable.
