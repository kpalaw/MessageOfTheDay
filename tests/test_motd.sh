#!/usr/bin/env bash
set -e

HOST=127.0.0.1
PORT=5555
CLIENT=../build/motd-client

echo "Test 0: Checking server is reachable..."
$CLIENT $HOST $PORT read >/dev/null

echo "Test 1: read"
$CLIENT $HOST $PORT read

echo "Test 2: simple write"
$CLIENT $HOST $PORT write "Hello World"

echo "Test 3: read after write"
$CLIENT $HOST $PORT read

echo "Test 4: overwrite"
$CLIENT $HOST $PORT write "New Message"
$CLIENT $HOST $PORT read

echo "Test 5: empty message"
$CLIENT $HOST $PORT write ""
$CLIENT $HOST $PORT read

echo "Test 6: long message"
LONG_MSG=$(printf 'A%.0s' {1..10000})
$CLIENT $HOST $PORT write "$LONG_MSG"
$CLIENT $HOST $PORT read | wc -c

echo "Test 7: special characters"
$CLIENT $HOST $PORT write "!@#$%^&*()_+-=[]{};':,.<>/?"
$CLIENT $HOST $PORT read

echo "Test 8: concurrent writes"
for i in {1..10}; do
  $CLIENT $HOST $PORT write "writer-$i" &
done
wait
$CLIENT $HOST $PORT read

echo "Test 9: concurrent reads"
for i in {1..5}; do
  $CLIENT $HOST $PORT read  &
done
wait

echo "Test 10: persistence manual check"
$CLIENT $HOST $PORT write "Persistent Message"
$CLIENT $HOST $PORT read
wait

echo "Test 11: 100 concurrent reads"
for i in {1..100}
do
  $CLIENT $HOST $PORT read &
done
wait

echo "Test 12: mixed load"
for i in {1..50}
do
  $CLIENT $HOST $PORT read &
  $CLIENT $HOST $PORT write "msg-$i" &
  $CLIENT $HOST $PORT read &
done
wait


echo "Test 13: invalid operation (access.log may contain ERROR detail="read_until: End of file")"
if $CLIENT $HOST $PORT invalid_command ; then
    echo "FAILED: invalid command accepted"
    exit 1
else
    echo "PASS"
fi

echo "Test 14: missing write message (access.log may contain ERROR detail="read_until: End of file")"
if $CLIENT $HOST $PORT write ; then
    echo "FAILED: write without message accepted"
    exit 1
else
    echo "PASS"
fi

echo "Test 15: wrong port"
if $CLIENT $HOST 9999 read ; then
    echo "FAILED: connection unexpectedly succeeded"
    exit 1
else
    echo "PASS"
fi

echo "Test 16: BADCOMMAND With nc" 
echo "BADCOMMAND" | nc 127.0.0.1 5555

echo "Test 17: shutdown"
$CLIENT $HOST $PORT shutdown
wait

echo "All tests completed"