# simpletmp: a simple Linux I2C driver

Reads a TMP102-style temperature sensor and reports it through the kernel's
hwmon interface, in millidegrees Celsius. Written for kernel 6.8
(Ubuntu 24.04).

## Build and test without hardware

`test.sh` uses `i2c-stub`, a kernel module that simulates an I2C chip.
Use a VM with Secure Boot disabled.

```sh
sudo apt install build-essential linux-headers-$(uname -r) i2c-tools
make
sudo sh test.sh
```

If `modprobe i2c-stub` fails, also install `linux-modules-extra-$(uname -r)`.

## Use with a real sensor

For a sensor at address 0x48 on bus 1:

```sh
sudo insmod simpletmp.ko
echo simpletmp 0x48 | sudo tee /sys/bus/i2c/devices/i2c-1/new_device
cat /sys/bus/i2c/devices/1-0048/hwmon/hwmon*/temp1_input
```

## How it works

1. `module_i2c_driver` registers the driver with the I2C core.
2. When a device named `simpletmp` appears, the core calls `st_probe`.
3. `st_probe` checks the bus and the chip, then registers with hwmon.
4. Reading `temp1_input` calls `st_read`, which reads register 0 over I2C.

## License

GPL-2.0
