#!/usr/bin/env bash
# Rebuild ATV Offroad Fury from the disc image, then refresh the standalone package.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ISO="$ROOT/disc/ATV Offroad Fury (USA) (v3.01).iso"
PC="$ROOT/ATV-Offroad-Fury-PC"
[ -f "$ISO" ] || { echo "Missing disc image: $ISO" >&2; exit 1; }

cd "$ROOT/upstream/ps2-native-recomp"
bash scripts/port.sh atv1 "../../disc/ATV Offroad Fury (USA) (v3.01).iso" --native-only

for file in ps2run.exe SDL2.dll dxcompiler.dll dxil.dll; do
  cp "build/native-atv1/$file" "$PC/$file"
done
mkdir -p "$PC/game"
echo "Rebuild complete. Package updated: $PC"
