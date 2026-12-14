#!/usr/bin/env bash
# One-time setup for building JNGL-1's FM-1 firmware.
#   1. fm1-base (with felucca-bsp inside), pinned, into ./fm1-base
#   2. its pinned toolchain: JieLi's Linux toolchain, the 3 AC79 SDK files, Node (all hash-checked)
# macOS: install Docker Desktop (or podman) first; JieLi's toolchain is Linux x86-64 and fm1-base runs it in a
# container. Linux x86-64 runs it natively. Python 3 with Pillow (Homebrew's python has the libraqm the fonts need).
set -euo pipefail
cd "$(dirname "$0")/.."
FM1_BASE_COMMIT=12f0a0d5aed45fa0a80f8c748b81db2cfa79279c   # verified 2026-12-06
if [ ! -d fm1-base ]; then
  git clone https://github.com/charlesvestal/fm1-base fm1-base
fi
git -C fm1-base fetch --quiet origin
git -C fm1-base checkout --quiet "$FM1_BASE_COMMIT"
git -C fm1-base submodule update --init --recursive
sh fm1-base/tools/setup_toolchain.sh --only jieli,ac79-sdk
python3 -c "import PIL" 2>/dev/null || pip3 install Pillow
echo
echo "==> ready. Build with: scripts/build_fm1.sh   (or --host for the simulator, --web for the browser emulator)"
