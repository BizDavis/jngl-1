#!/usr/bin/env bash
# Build JNGL-1 for the FM-1 (after scripts/setup_fm1.sh).
#   scripts/build_fm1.sh            the firmware: platform/fm1/build/jngl1.fwsc
#   scripts/build_fm1.sh --host     the host simulator: platform/fm1/build/host/jngl1_host
#   scripts/build_fm1.sh --web      the browser emulator: platform/fm1/build/emu/ (needs emcc)
#   scripts/build_fm1.sh install    build, then install on a connected FM-1 over USB (pip3 install mido python-rtmidi)
set -euo pipefail
cd "$(dirname "$0")/.."
# platform/fm1/core must be a symlink to ../../core (fm1-base builds only files inside the app folder)
[ -L platform/fm1/core ] || { rm -rf platform/fm1/core; ln -s ../../core platform/fm1/core; }
PY="${PYTHON:-python3}"
if [ "${1:-}" = "install" ]; then
  "$PY" fm1-base/tools/build.py platform/fm1
  exec "$PY" fm1-base/tools/fm1_install.py platform/fm1/build/jngl1.fwsc
fi
exec "$PY" fm1-base/tools/build.py platform/fm1 "$@"
