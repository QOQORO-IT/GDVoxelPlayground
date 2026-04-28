#!/usr/bin/env bash
set -euo pipefail

emcc main.cpp \
  -O3 \
  -s WASM=1 \
  -s USE_WEBGL2=1 \
  -s FULL_ES3=1 \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s EXPORTED_RUNTIME_METHODS=['ccall','cwrap'] \
  --shell-file index.html \
  -o demo.html

echo "Built web_demo/demo.html"
