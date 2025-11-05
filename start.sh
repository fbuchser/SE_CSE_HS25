#!/bin/bash

# LAMA Game Test Launcher
# Starts server and two clients for testing

set -e

# Check if we're in the right directory
if [ ! -f "CMakeLists.txt" ]; then
    echo "Error: Run this script from the project root directory"
    exit 1
fi

# Check if executables exist
if [ ! -f "build/Server" ] || [ ! -f "build/Client" ]; then
    echo "❌ Error: Executables not found. Please build the project first:"
    echo "  cd build && make"
    exit 1
fi

# Function to cleanup background processes on exit
cleanup() {
    echo "Shutting down..."
    
    # Kill each process explicitly if it's still running
    [ -n "$CLIENT2_PID" ] && kill "$CLIENT2_PID" 2>/dev/null || true
    [ -n "$CLIENT1_PID" ] && kill "$CLIENT1_PID" 2>/dev/null || true
    [ -n "$SERVER_PID" ] && kill "$SERVER_PID" 2>/dev/null || true
    
    # Wait for all our processes to finish
    [ -n "$CLIENT2_PID" ] && wait "$CLIENT2_PID" 2>/dev/null || true
    [ -n "$CLIENT1_PID" ] && wait "$CLIENT1_PID" 2>/dev/null || true
    [ -n "$SERVER_PID" ] && wait "$SERVER_PID" 2>/dev/null || true
    
    echo "Shutdown complete"
}

trap cleanup EXIT INT TERM

# Change to build directory once
cd build

# Start server in background
echo "Starting server on 127.0.0.1:12345..."
./Server 127.0.0.1 12345 &
SERVER_PID=$!

# Wait a moment for server to start
sleep 1

# Start first client
echo "Starting Client 1..."
./Client &
CLIENT1_PID=$!

# Start second client  
echo "Starting Client 2..."
./Client &
CLIENT2_PID=$!

echo "All components started successfully!"


# Wait for all background processes
wait