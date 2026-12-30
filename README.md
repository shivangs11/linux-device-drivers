# Linux device drivers

Three small, readable Linux kernel modules. None needs real hardware to try.

| Folder | Driver | Kernel interface |
|--------|--------|------------------|
| [chardev](chardev) | in-memory character device | `cdev`, `file_operations`, `ioctl` |
| [i2c-temp](i2c-temp) | I2C temperature sensor | `i2c_driver`, `hwmon` |
| [uart-loopback](uart-loopback) | virtual loopback UART | serial core, `uart_ops` |

Each folder has its own build and test instructions.

**Status:** not yet compiled or tested.

## License

GPL-2.0
