#!/usr/bin/env bash
set -e

HOST=127.0.0.1
PORT=5555
CLIENT=../build/motd-client

echo "Test 8: concurrent writes"
for i in {1..10000}; do
  $CLIENT $HOST $PORT write "writer-$i" &
done

wait
echo "All tests completed"