#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd)"
export XDG_CONFIG_HOME="$root/config"
export XDG_CACHE_HOME="$root/cache"
export PIPEWIRE_LATENCY=256/48000
export PIPEWIRE_ALSA='{ alsa.period-bytes=2048 alsa.buffer-bytes=8192 }'
unset LD_PRELOAD
cd "$root"

rom="$root/rom/gt-advance-3.gba"
rom_hash="$(sha256sum "$rom" | cut -d' ' -f1)"
[[ "$rom_hash" == f583ea5911c963774f8f26941c6cc4c5512d4586c2933fdd8829124041535c03 ]]
native="$root/native/out/gt-advance-3.so"
engine="$root/tools/recomp-gt"
export GT_ADVANCE_RENDERER="$root/native/projecao.so"
cache="$XDG_CACHE_HOME/gba-recomp/t5"
mkdir -p "$cache" "$root/logs"
[[ -r "$native" && -r "$GT_ADVANCE_RENDERER" ]]
ln -sfn "$native" "$cache/$rom_hash.so"
options=(--no-bios --status)
if [[ "${GTADVANCE3_DIAGNOSTIC:-0}" == 1 ]]; then
    export GT_ADVANCE_VIDEO_LOG=1
    export RECOMP_TRACE_FALLBACK=1
    export RECOMP_RECORD_INPUT="$root/logs/sessao.inputs"
    options+=(--stats)
fi

"$engine" play "$rom" "${options[@]}" >"$root/logs/jogo.log" 2>&1 &
game_pid=$!
input_pid=
if [[ -n "${DISPLAY:-}" ]]; then
    python3 "$root/project/gatilhos.py" "$game_pid" >"$root/logs/gatilhos.log" 2>&1 &
    input_pid=$!
fi
cleanup() {
    if [[ -n "$input_pid" ]]; then
        kill -TERM "$input_pid" 2>/dev/null || true
        wait "$input_pid" 2>/dev/null || true
    fi
}
trap cleanup EXIT
trap 'kill -TERM "$game_pid" 2>/dev/null || true' INT TERM

# Enter fullscreen when the game window owns the focus.
if [[ -n "${DISPLAY:-}" ]] && command -v xdotool >/dev/null; then
    for ((attempt = 0; attempt < 150; attempt++)); do
        kill -0 "$game_pid" 2>/dev/null || break
        win="$(xdotool getwindowfocus 2>/dev/null || true)"
        title="$(xdotool getwindowname "$win" 2>/dev/null || true)"
        if [[ "$title" == gt-advance-3* && "$(xdotool getwindowpid "$win" 2>/dev/null)" == "$game_pid" ]]; then
            sleep 0.7
            if [[ "$(xdotool getwindowfocus 2>/dev/null)" != "$win" ]]; then
                continue
            fi
            read -r screen_width screen_height < <(xdotool getdisplaygeometry)
            read -r win_width win_height < <(xdotool getwindowgeometry --shell "$win" | awk -F= '/^(WIDTH|HEIGHT)=/ {print $2}' | paste -sd ' ')
            if [[ "$win_width" != "$screen_width" || "$win_height" != "$screen_height" ]]; then
                xdotool keydown F11 || true
                sleep 0.07
                xdotool keyup F11 || true
            fi
            break
        fi
        sleep 0.1
    done
fi
wait "$game_pid"

