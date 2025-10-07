#!/bin/bash
# from project root
cd cpp-core
mkdir -p build && cd build
cmake ..
make
# binary will be at cpp-core/build/docksentry
