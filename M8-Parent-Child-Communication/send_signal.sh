#!/bin/bash

#Note: you need to give this file execution rights

# Find the child process automatically
CHILD_PID=$(pgrep -P $(pgrep parent))

if [ -z "$CHILD_PID" ]; then
    echo "Child process not found!"
    exit 1
fi

echo "Sending SIGSTP to child process (PID: $CHILD_PID) every 3 seconds..."

# Send SIGTSTP 5 times with delays
for i in {1..5}; do
    echo "Sending SIGTSTP to child (PID: $CHILD_PID)"
    kill -SIGTSTP $CHILD_PID
    sleep 3
done

# Send SIGTERM to terminate the child
echo "Done sending signals. Now Sending SIGTERM to child."
kill -SIGTERM $CHILD_PID
