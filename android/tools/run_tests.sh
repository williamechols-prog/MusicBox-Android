#!/bin/sh
cd "$(dirname "$0")" && g++ -std=c++17 -O2 -Wall -Wno-unused-function -Wno-unused-variable test_core.cpp ../app/src/main/cpp/engine.cpp -o /tmp/test_core -lpthread && /tmp/test_core "$@"
