# simplechar: a simple Linux character device driver

A loadable kernel module that creates `/dev/simplechar`, a 4 KiB in-memory file.

- `open`, `release`, `read`, `write`, `llseek`
- `ioctl`: clear the buffer, get the data length
- Mutex protection for concurrent access
- `O_TRUNC` and `O_APPEND` behave as for a regular file

The buffer is shared by all openers and is lost when the module is unloaded.

## Build

Use a Linux machine or VM (Ubuntu/Debian shown):

```sh
sudo apt install build-essential linux-headers-$(uname -r)
make
```

## Load and try

```sh
sudo insmod simplechar.ko
sudo dmesg | tail -n 1
ls -l /dev/simplechar

echo "hello kernel" | sudo tee /dev/simplechar > /dev/null
sudo cat /dev/simplechar

sudo ./test_simplechar

sudo rmmod simplechar
```

If `insmod` fails with "Key was rejected by service", Secure Boot is blocking
unsigned modules. Use a VM with Secure Boot disabled, or sign the module.

## How it fits together

| Step | Call | Purpose |
|------|------|---------|
| 1 | `alloc_chrdev_region` | reserve a major/minor number |
| 2 | `cdev_init`, `cdev_add` | attach `file_operations` to that number |
| 3 | `class_create`, `device_create` | let udev create the `/dev` node |

Unloading, and error handling during load, undo these steps in reverse order.

## License

GPL-2.0
