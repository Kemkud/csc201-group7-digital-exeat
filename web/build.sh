#!/bin/sh
# Turns the C code into web/exeat.wasm, the file that the website runs.
# It needs the Zig compiler:  python -m pip install ziglang
# Run it from the main folder of the project:  sh web/build.sh
set -e
PYTHON=$(command -v python3 || command -v python)
"$PYTHON" -m ziglang cc -target wasm32-wasi -mexec-model=reactor -std=c99 -Os -Wall -Wextra \
    core/*.c web/c/*.c lib/*.c -o web/exeat.wasm -Wl,--strip-all -Wl,-z,stack-size=262144
ls -l web/exeat.wasm
