#!/bin/bash
# Opens one full-screen terminal for recording a demo of the proxy, split
# into three tmux panes:
#
#   +-------------------+-------------------+
#   | 1 origin server   | 2 proxy           |
#   +-------------------+-------------------+
#   | 3 client (command is one Up-arrow away)|
#   +---------------------------------------+
#
# Start the screen recorder, click the client pane, press Up then Enter.
# When the status page has printed, click the proxy pane and press Ctrl-C.
# F11 leaves full screen; `tmux kill-session -t proxy-demo` ends the demo.
set -e
FINAL="$(cd "$(dirname "$0")/.." && pwd)"
SCRIPTS="$FINAL/scripts"
SESSION=proxy-demo
T="tmux -f $SCRIPTS/demo.tmux.conf"

tmux kill-session -t "$SESSION" 2>/dev/null || true
sleep 0.5
if ss -ltn | grep -qE ':(8000|8080) '; then
    echo "Port 8000 or 8080 is already in use; stop the old server/proxy first." >&2
    exit 1
fi

make -s -C "$FINAL/proxy_server"

pane_cmd() {  # dir, then VAR=value pairs for demo_rc.sh
    local dir="$1"; shift
    printf 'env DEMO_DIR=%q' "$dir"
    printf ' %q' "$@"
    printf ' bash --rcfile %q -i' "$SCRIPTS/demo_rc.sh"
}

# A large default size so the layout is right before the window attaches.
$T new-session -d -s "$SESSION" -x 240 -y 60 \
    "$(pane_cmd "$FINAL/target_server" DEMO_RUN="python3 web_server.py")"
$T select-pane -t "$SESSION:0.0" -T "1 · origin server  :8000"
sleep 1  # let the origin bind :8000 before the proxy starts

# Origin log lines are ~76 characters, the proxy's ~66: give the origin pane
# the wider share so neither wraps once the font is zoomed in.
$T split-window -h -l 47% -t "$SESSION:0.0" \
    "$(pane_cmd "$FINAL/proxy_server" DEMO_RUN="./http_proxy 4")"
$T select-pane -t "$SESSION:0.1" -T "2 · proxy  :8080  (4 worker threads)"

$T split-window -v -f -l 40% -t "$SESSION:0" \
    "$(pane_cmd "$FINAL/proxy_server" \
        DEMO_READY="./curl-api.sh && curl -s http://localhost:8080/proxy-status | head -25")"
$T select-pane -t "$SESSION:0.2" -T "3 · client  (curl through the proxy)"

# setsid -f: Ptyxis outlives this script even if it wasn't running before.
setsid -f ptyxis --new-window --fullscreen -T "proxy demo" -- \
    tmux attach -t "$SESSION" >/dev/null 2>&1

# To turn a recording into the README GIF (Final/docs/demo.gif), trim it to
# the full-screen part and run, with START/END in seconds:
#   ffmpeg -i rec.webm -vf fps=30 -c:v libx264 -crf 10 master.mp4   # makes it seekable
#   ffmpeg -i master.mp4 -vf "trim=start=START:end=END,setpts=PTS-STARTPTS,\
#     tpad=stop_mode=clone:stop_duration=3,fps=12,scale=1280:-1:flags=lanczos,\
#     split[a][b];[a]palettegen=max_colors=64:stats_mode=diff[p];\
#     [b][p]paletteuse=dither=none:diff_mode=rectangle" -loop 0 demo.gif
