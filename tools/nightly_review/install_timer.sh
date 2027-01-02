#!/bin/sh
# Installs the systemd user timer that runs nightly_review.py every 30 minutes
# (docs/NIGHTLY-REVIEW.md), from the checkout this script is in, and makes the
# private ntfy topic the phone subscribes to if there is none yet.
#
#   tools/nightly_review/install_timer.sh
set -eu

checkout=$(cd "$(dirname "$0")/../.." && pwd)
units="$HOME/.config/systemd/user"
config="$HOME/.config/opengold-nightly-review"
mkdir -p "$units" "$config"

# gh, claude and podman: Homebrew's bin and ~/.local/bin are not on systemd's PATH.
search_path="$HOME/.local/bin:/home/linuxbrew/.linuxbrew/bin:/usr/local/bin:/usr/bin:/bin"

cat > "$units/opengold-nightly-review.service" <<EOF
[Unit]
Description=OpenGoldBox pull request review

[Service]
Type=oneshot
WorkingDirectory=$checkout
Environment=PATH=$search_path
ExecStart=/usr/bin/python3 $checkout/tools/nightly_review/nightly_review.py
# Each pull request may build and test for up to 4 hours.
TimeoutStartSec=20h
EOF

cat > "$units/opengold-nightly-review.timer" <<EOF
[Unit]
Description=Review OpenGoldBox's pull requests every 30 minutes

[Timer]
OnCalendar=*:0/30
# Runs missed while the machine was off or asleep are made up by one run when it is back.
Persistent=true

[Install]
WantedBy=timers.target
EOF

if [ ! -s "$config/ntfy_topic" ]; then
    # The topic is the only secret: anyone who knows it can read and post.
    (umask 077 && printf 'opengold-%s\n' "$(head -c 18 /dev/urandom | base64 | tr -dc 'a-zA-Z0-9')" \
        > "$config/ntfy_topic")
fi

systemctl --user daemon-reload
systemctl --user enable --now opengold-nightly-review.timer
systemctl --user list-timers opengold-nightly-review.timer --no-pager
echo "Subscribe to this topic in the ntfy app: $(cat "$config/ntfy_topic")"
