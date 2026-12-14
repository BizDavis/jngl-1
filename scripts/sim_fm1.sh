#!/usr/bin/env bash
# Run JNGL-1's scripted host simulator test: every page as a PNG in platform/fm1/build/host/shots/
set -euo pipefail
cd "$(dirname "$0")/.."
# platform/fm1/core must be a symlink to ../../core (fm1-base builds only files inside the app folder)
[ -L platform/fm1/core ] || { rm -rf platform/fm1/core; ln -s ../../core platform/fm1/core; }
python3 fm1-base/tools/build.py platform/fm1 --host
mkdir -p platform/fm1/build/host/shots
platform/fm1/build/host/jngl1_host platform/fm1/tests/screens.txt platform/fm1/build/host/shots
