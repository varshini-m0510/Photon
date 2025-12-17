#!/bin/bash

mkdir -p build

echo "Compiling Order Matching Engine..."

# Compile source files
g++ -std=c++1z -Wall -Wextra -O3 -I./include \
    -o build/matching_engine \
    src/main.cpp src/order_book.cpp src/matching_engine.cpp

if [ $? -eq 0 ]; then
    echo "Build successful: build/matching_engine"
else
    echo "Build failed"
    exit 1
fi

echo ""
echo "Compiling tests..."

# Compile tests
g++ -std=c++1z -Wall -Wextra -O3 -I./include \
    -o build/test_matching_engine \
    tests/test_matching_engine.cpp src/order_book.cpp src/matching_engine.cpp

if [ $? -eq 0 ]; then
    echo "Test build successful: build/test_matching_engine"
else
    echo "Test build failed"
    exit 1
fi
