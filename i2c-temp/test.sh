#!/bin/sh
# Test simpletmp against a simulated chip (i2c-stub). Run: sudo sh test.sh
set -e

modprobe i2c-dev
modprobe hwmon
modprobe i2c-stub chip_addr=0x48
trap 'rmmod simpletmp 2>/dev/null; rmmod i2c-stub' EXIT

bus=$(grep -l "SMBus stub driver" /sys/bus/i2c/devices/i2c-*/name |
      sed 's|.*/i2c-\([0-9]*\)/name|\1|')
dev=/sys/bus/i2c/devices/i2c-$bus

# i2cset writes the low byte first, so the two bytes are given swapped
i2cset -y "$bus" 0x48 0x00 0x0019 w
insmod ./simpletmp.ko
echo simpletmp 0x48 > "$dev/new_device"

fail=0
check() {
	got=$(cat /sys/bus/i2c/devices/"$bus"-0048/hwmon/hwmon*/temp1_input)
	if [ "$got" = "$1" ]; then
		echo "PASS  $got"
	else
		echo "FAIL  expected $1, got $got"
		fail=1
	fi
}

check 25000
i2cset -y "$bus" 0x48 0x00 0x00e7 w
check -25000

echo 0x48 > "$dev/delete_device"
exit $fail
