#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
if [[ -n ${PSPDEV:-} ]]; then
    export PATH="$PSPDEV/bin:$PSPDEV/psp/bin:$PATH"
fi
if ! command -v psp-config >/dev/null; then
    printf 'PSPSDK is required. Set PSPDEV or add psp-config to PATH.\n' >&2
    exit 1
fi

read -r upstream revision < "$root/engine.lock"
engine="$root/out/external/blues"
mkdir -p "$root/out/external" "$root/out/psp"
if [[ ! -d "$engine/.git" ]]; then
    git clone "$upstream" "$engine"
    git -C "$engine" checkout --detach "$revision"
fi
if [[ $(git -C "$engine" rev-parse HEAD) != "$revision" || -n $(git -C "$engine" status --porcelain) ]]; then
    printf 'Expected a clean blues checkout at %s in %s\n' "$revision" "$engine" >&2
    exit 1
fi

build=$(mktemp -d "$root/out/psp/prehistorik2-XXXXXX")
python3 "$root/scripts/apply_port.py" "$engine" "$build"
make -C "$build" -f "$root/games/prehistorik2/psp.mk" NATIVE_ROOT="$root" BLUES_ROOT="$engine" -j2
printf '%s\n' "$revision" > "$build/engine-revision.txt"
(cd "$build" && sha256sum EBOOT.PBP > SHA256SUMS)
printf 'BUILD_OUTPUT=%s\n' "$build"
