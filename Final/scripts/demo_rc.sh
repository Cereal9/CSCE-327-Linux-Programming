# Startup file for each demo pane (used by demo.sh, not run directly).
# Short prompt so the recording shows no user or host name.
PS1='\W \$ '
cd "$DEMO_DIR" || return
clear

if [ -n "$DEMO_RUN" ]; then
    # Echo the command as if it were typed, then run it.
    printf '%s $ %s\n' "${PWD##*/}" "$DEMO_RUN"
    history -s "$DEMO_RUN"
    eval "$DEMO_RUN"
elif [ -n "$DEMO_READY" ]; then
    # Leave the command one Up-arrow away, ready for the recording.
    history -s "$DEMO_READY"
fi
