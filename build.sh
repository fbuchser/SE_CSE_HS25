#!/bin/bash

mkdir build
cd build
cmake ..
make -j$(nproc)

GTEST_COLOR=1 ctest --output-on-failure --progress --force-new-ctest-process
