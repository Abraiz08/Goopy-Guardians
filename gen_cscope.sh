#!/bin/sh
find $(pwd) -name '*.h' \
-o  -name '*.hpp' \
-o  -name '*.inl' \
-o  -name '*.c' \
-o  -name '*.cpp' \
> $(pwd)/cscope.files
cscope -b -q
export CSCOPE_DB=$(pwd)/cscope.out
