#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail

usage() { echo "Usage: $0 [--check]" >&2; exit 2; }
check_only=0
if [[ $# -eq 1 && "$1" == "--check" ]]; then check_only=1
elif [[ $# -ne 0 ]]; then usage
fi

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd -- "$script_dir/.." && pwd)"
plugins="$HOME/Library/Audio/Plug-Ins"
formats=(VST3 AU CLAP)
sources=(
  "$root/build/Convect_artefacts/Release/VST3/Convect.vst3"
  "$root/build/Convect_artefacts/Release/AU/Convect.component"
  "$root/build/Convect_artefacts/Release/CLAP/Convect.clap"
)
folders=(VST3 Components CLAP)
bundles=(Convect.vst3 Convect.component Convect.clap)

verify() {
  /usr/bin/codesign --verify --deep --strict "$1" >/dev/null
}

if (( check_only )); then
  for i in "${!formats[@]}"; do
    destination="$plugins/${folders[$i]}/${bundles[$i]}"
    [[ -d "$destination" ]] || { echo "Missing: $destination" >&2; exit 1; }
    verify "$destination" || { echo "Invalid signature: $destination" >&2; exit 1; }
    echo "Verified ${formats[$i]}: $destination"
  done
  exit 0
fi

# Validate all inputs and refuse all conflicting destinations before copying anything.
for i in "${!formats[@]}"; do
  [[ -d "${sources[$i]}" ]] || { echo "Missing build bundle: ${sources[$i]}" >&2; exit 1; }
  verify "${sources[$i]}" || { echo "Invalid source signature: ${sources[$i]}" >&2; exit 1; }
  destination="$plugins/${folders[$i]}/${bundles[$i]}"
  if [[ -e "$destination" ]]; then
    if ! diff -qr "${sources[$i]}" "$destination" >/dev/null; then
      echo "Refusing to replace different bundle: $destination" >&2
      exit 1
    fi
  fi
done

for i in "${!formats[@]}"; do
  destination="$plugins/${folders[$i]}/${bundles[$i]}"
  if [[ -e "$destination" ]]; then
    echo "Unchanged ${formats[$i]}: $destination"
    continue
  fi
  mkdir -p "$(dirname -- "$destination")"
  /usr/bin/ditto --noqtn "${sources[$i]}" "$destination"
  verify "$destination" || { echo "Installed signature check failed: $destination" >&2; exit 1; }
  echo "Installed ${formats[$i]}: $destination"
done
