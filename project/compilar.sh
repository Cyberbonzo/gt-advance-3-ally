#!/usr/bin/env bash
# Build from a clean GBA-Recomp v0.4 checkout and the owner's own US cartridge.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
src="$(cd "${1:?Informe o caminho do checkout do GBA-Recomp}" && pwd)"
[ "$(git -C "$src" rev-parse HEAD)" = de4edf59b872d887046d6a3b005e2df551b6d44c ]
patch="$root/project/gt-advance-runtime.patch"
if git -C "$src" apply --check "$patch" 2>/dev/null; then
    git -C "$src" apply "$patch"
else
    git -C "$src" apply --reverse --check "$patch"
fi
(cd "$src" && CARGO_PROFILE_RELEASE_LTO=false cargo build --release --locked -p recomp)
mkdir -p "$root/tools" "$root/native" "$root/logs"
install -m 755 "$src/target/release/recomp" "$root/tools/recomp-gt.next"
strip --strip-debug "$root/tools/recomp-gt.next"
mv -f "$root/tools/recomp-gt.next" "$root/tools/recomp-gt"
cc -std=c11 -O3 -shared -fPIC "$root/project/gt-video.c" -lm -o "$root/native/projecao.next.so"
mv -f "$root/native/projecao.next.so" "$root/native/projecao.so"
rom="$root/rom/gt-advance-3.gba"
[[ "$(sha256sum "$rom" | cut -d' ' -f1)" == f583ea5911c963774f8f26941c6cc4c5512d4586c2933fdd8829124041535c03 ]]
cd "$root/native"
args=(--ram)
if [[ -f "$root/project/corrida.labels" ]]; then args+=(--labels "$root/project/corrida.labels"); fi
"$root/tools/recomp-gt" build "$rom" "${args[@]}"
