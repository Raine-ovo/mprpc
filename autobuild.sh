#!/bin/bash

# 判断是否存在 build 文件夹
if [ ! -d "build" ]; then
    mkdir build
fi

cd build
rm -rf *

cmake ..
make -j4