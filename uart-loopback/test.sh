#!/bin/sh
# Send a line through the loopback UART and read it back. Run: sudo sh test.sh
set -e

insmod ./vuart.ko
trap 'exec 3>&-; rmmod vuart' EXIT
sleep 1		# let udev create the device node

exec 3<>/dev/ttyVUART0
stty 115200 raw -echo <&3

printf 'hello uart\n' >&3
got=$(timeout 2 head -n 1 <&3) || true

if [ "$got" = "hello uart" ]; then
	echo "PASS  received: $got"
else
	echo "FAIL  received: '$got'"
	exit 1
fi
