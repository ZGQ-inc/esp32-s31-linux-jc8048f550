# SPDX-License-Identifier: MIT
# Example for /mnt/sd/autostart.sh. The board runs that file at each boot,
# as root, after the card and Wi-Fi start. Copy this file there and change
# it. Its output is in /tmp/autostart.log.

echo "JC8048F550 autostart ran at $(date -u)"
