#!/bin/sh
# SPDX-License-Identifier: MIT
# Optional p4 on the root disk mounted at /home (e.g. half of a large card).
# Missing or unformatted p4 is ignored so standard 3-partition images boot.

. /etc/default/disk
[ -n "${DISK:-}" ] || exit 0
case "$DISK" in
*mmcblk*) P4=${DISK}p4 ;;
*) P4=${DISK}4 ;;
esac

case "$1" in
start)
	[ -b "$P4" ] || exit 0
	while read -r _ mp _; do
		[ "$mp" = /home ] && exit 0
	done < /proc/mounts
	mkdir -p /home
	if mount -t ext4 -o rw,noatime "$P4" /home 2>/dev/null; then
		echo "disk: $P4 on /home"
	else
		echo "disk: $P4 will not mount on /home"
	fi
	;;
stop)
	mountpoint -q /home && umount /home
	;;
esac

exit 0
