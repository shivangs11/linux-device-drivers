// SPDX-License-Identifier: GPL-2.0
/*
 * vuart - a virtual UART on the serial core, wired in loopback:
 * every byte written to /dev/ttyVUART0 is received on the same port.
 * Written for kernel 6.8.
 */
#include <linux/err.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/serial_core.h>
#include <linux/tty.h>
#include <linux/tty_flip.h>

static struct platform_device *vu_pdev;

static struct uart_driver vu_driver = {
	.owner       = THIS_MODULE,
	.driver_name = "vuart",
	.dev_name    = "ttyVUART",
	.nr          = 1,
};

/* plays the role of the RX interrupt handler on real hardware */
static void vu_receive(struct uart_port *port, u8 ch)
{
	port->icount.rx++;
	uart_insert_char(port, 0, 0, ch, TTY_NORMAL);
}

/* called by the serial core with the port lock held */
static void vu_start_tx(struct uart_port *port)
{
	u8 ch;

	uart_port_tx(port, ch,
		     true,			/* transmitter always ready */
		     vu_receive(port, ch));	/* "wire" TX back to RX */

	tty_flip_buffer_push(&port->state->port);
}

static void vu_stop_tx(struct uart_port *port) { }
static void vu_stop_rx(struct uart_port *port) { }
static void vu_set_mctrl(struct uart_port *port, unsigned int mctrl) { }
static void vu_shutdown(struct uart_port *port) { }

static int vu_startup(struct uart_port *port)
{
	return 0;
}

static unsigned int vu_tx_empty(struct uart_port *port)
{
	return TIOCSER_TEMT;
}

static unsigned int vu_get_mctrl(struct uart_port *port)
{
	return TIOCM_CTS | TIOCM_DSR | TIOCM_CAR;
}

static void vu_set_termios(struct uart_port *port, struct ktermios *termios,
			   const struct ktermios *old)
{
	unsigned int baud;

	/* real hardware would program its divisor and frame format here */
	baud = uart_get_baud_rate(port, termios, old, 50, port->uartclk / 16);
	uart_update_timeout(port, termios->c_cflag, baud);
}

static const char *vu_type(struct uart_port *port)
{
	return "VUART";
}

static void vu_config_port(struct uart_port *port, int flags)
{
	/* any value other than PORT_UNKNOWN marks the port as usable */
	port->type = PORT_16550A;
}

static const struct uart_ops vu_ops = {
	.tx_empty    = vu_tx_empty,
	.set_mctrl   = vu_set_mctrl,
	.get_mctrl   = vu_get_mctrl,
	.stop_tx     = vu_stop_tx,
	.start_tx    = vu_start_tx,
	.stop_rx     = vu_stop_rx,
	.startup     = vu_startup,
	.shutdown    = vu_shutdown,
	.set_termios = vu_set_termios,
	.type        = vu_type,
	.config_port = vu_config_port,
};

static struct uart_port vu_port = {
	.ops      = &vu_ops,
	.iotype   = UPIO_MEM,
	.flags    = UPF_BOOT_AUTOCONF,
	.fifosize = 64,
	.uartclk  = 1843200,
};

static int __init vu_init(void)
{
	struct ktermios *tio;
	int ret;

	ret = uart_register_driver(&vu_driver);
	if (ret)
		return ret;

	/*
	 * Start in raw mode. With echo on, a loopback port would echo every
	 * received byte back to itself forever.
	 */
	tio = &vu_driver.tty_driver->init_termios;
	tio->c_iflag = 0;
	tio->c_oflag = 0;
	tio->c_lflag = 0;

	vu_pdev = platform_device_register_simple("vuart", -1, NULL, 0);
	if (IS_ERR(vu_pdev)) {
		ret = PTR_ERR(vu_pdev);
		goto err_driver;
	}

	vu_port.dev = &vu_pdev->dev;
	ret = uart_add_one_port(&vu_driver, &vu_port);
	if (ret)
		goto err_pdev;

	return 0;

err_pdev:
	platform_device_unregister(vu_pdev);
err_driver:
	uart_unregister_driver(&vu_driver);
	return ret;
}

static void __exit vu_exit(void)
{
	uart_remove_one_port(&vu_driver, &vu_port);
	platform_device_unregister(vu_pdev);
	uart_unregister_driver(&vu_driver);
}

module_init(vu_init);
module_exit(vu_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivang Sharma");
MODULE_DESCRIPTION("Virtual loopback UART driver");
