# vuart: a virtual loopback UART driver

A UART driver built on the Linux serial core. There is no hardware: bytes
written to `/dev/ttyVUART0` come straight back on the same port. Written for
kernel 6.8 (Ubuntu 24.04).

## Build and test

Use a VM with Secure Boot disabled.

```sh
sudo apt install build-essential linux-headers-$(uname -r)
make
sudo sh test.sh
```

## How it works

| Function | Role |
|----------|------|
| `uart_register_driver` | creates the `ttyVUART` tty driver |
| `uart_add_one_port` | adds port 0 |
| `vu_start_tx` | drains the transmit buffer |
| `vu_receive` | stands in for the RX interrupt handler |
| `vu_set_termios` | where baud rate and framing would be programmed |

The port starts in raw mode, because echo on a loopback port would repeat
every byte forever.

## License

GPL-2.0
