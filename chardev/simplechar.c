// SPDX-License-Identifier: GPL-2.0
/*
 * simplechar - a character device backed by a fixed-size kernel buffer.
 * /dev/simplechar behaves like a small in-memory file.
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/version.h>

#include "simplechar_ioctl.h"

#define DEVICE_NAME "simplechar"
#define BUF_SIZE    4096

static dev_t dev_num;
static struct cdev sc_cdev;
static struct class *sc_class;

static char sc_buf[BUF_SIZE];
static size_t sc_len;            /* bytes of valid data */
static DEFINE_MUTEX(sc_lock);    /* protects sc_buf and sc_len */

static void sc_clear_locked(void)
{
	memset(sc_buf, 0, sizeof(sc_buf));
	sc_len = 0;
}

static int sc_open(struct inode *inode, struct file *file)
{
	/* O_TRUNC (e.g. "echo hi > /dev/simplechar") discards old data */
	if ((file->f_mode & FMODE_WRITE) && (file->f_flags & O_TRUNC)) {
		if (mutex_lock_interruptible(&sc_lock))
			return -ERESTARTSYS;
		sc_clear_locked();
		mutex_unlock(&sc_lock);
	}
	pr_debug("opened\n");
	return 0;
}

static int sc_release(struct inode *inode, struct file *file)
{
	pr_debug("closed\n");
	return 0;
}

static ssize_t sc_read(struct file *file, char __user *ubuf, size_t count,
		       loff_t *ppos)
{
	ssize_t ret;

	if (mutex_lock_interruptible(&sc_lock))
		return -ERESTARTSYS;

	/* handles EOF, partial reads, copy_to_user and *ppos */
	ret = simple_read_from_buffer(ubuf, count, ppos, sc_buf, sc_len);

	mutex_unlock(&sc_lock);
	return ret;
}

static ssize_t sc_write(struct file *file, const char __user *ubuf,
			size_t count, loff_t *ppos)
{
	ssize_t ret;

	if (mutex_lock_interruptible(&sc_lock))
		return -ERESTARTSYS;

	if (file->f_flags & O_APPEND)
		*ppos = sc_len;

	if (count && *ppos >= BUF_SIZE) {
		ret = -ENOSPC;
		goto out;
	}

	ret = simple_write_to_buffer(sc_buf, BUF_SIZE, ppos, ubuf, count);
	if (ret > 0 && *ppos > sc_len)
		sc_len = *ppos;
out:
	mutex_unlock(&sc_lock);
	return ret;
}

static loff_t sc_llseek(struct file *file, loff_t offset, int whence)
{
	loff_t ret;

	if (mutex_lock_interruptible(&sc_lock))
		return -ERESTARTSYS;

	/* seek anywhere inside the buffer; SEEK_END is relative to the data */
	ret = generic_file_llseek_size(file, offset, whence, BUF_SIZE, sc_len);

	mutex_unlock(&sc_lock);
	return ret;
}

static long sc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	long ret = 0;
	__u32 len;

	switch (cmd) {
	case SIMPLECHAR_IOC_CLEAR:
		if (!(file->f_mode & FMODE_WRITE))
			return -EBADF;
		if (mutex_lock_interruptible(&sc_lock))
			return -ERESTARTSYS;
		sc_clear_locked();
		mutex_unlock(&sc_lock);
		break;

	case SIMPLECHAR_IOC_GET_LEN:
		if (mutex_lock_interruptible(&sc_lock))
			return -ERESTARTSYS;
		len = sc_len;
		mutex_unlock(&sc_lock);
		ret = put_user(len, (__u32 __user *)arg);
		break;

	default:
		ret = -ENOTTY;
	}
	return ret;
}

static const struct file_operations sc_fops = {
	.owner          = THIS_MODULE,
	.open           = sc_open,
	.release        = sc_release,
	.read           = sc_read,
	.write          = sc_write,
	.llseek         = sc_llseek,
	.unlocked_ioctl = sc_ioctl,
	.compat_ioctl   = compat_ptr_ioctl,
};

static int __init sc_init(void)
{
	struct device *dev;
	int ret;

	/* 1. reserve a major/minor number */
	ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
	if (ret)
		return ret;

	/* 2. connect the number to our file operations */
	cdev_init(&sc_cdev, &sc_fops);
	sc_cdev.owner = THIS_MODULE;
	ret = cdev_add(&sc_cdev, dev_num, 1);
	if (ret)
		goto err_region;

	/* 3. create a class and device so udev makes /dev/simplechar */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
	sc_class = class_create(DEVICE_NAME);
#else
	sc_class = class_create(THIS_MODULE, DEVICE_NAME);
#endif
	if (IS_ERR(sc_class)) {
		ret = PTR_ERR(sc_class);
		goto err_cdev;
	}

	dev = device_create(sc_class, NULL, dev_num, NULL, DEVICE_NAME);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		goto err_class;
	}

	pr_info("loaded, major %d minor %d\n", MAJOR(dev_num), MINOR(dev_num));
	return 0;

err_class:
	class_destroy(sc_class);
err_cdev:
	cdev_del(&sc_cdev);
err_region:
	unregister_chrdev_region(dev_num, 1);
	return ret;
}

static void __exit sc_exit(void)
{
	device_destroy(sc_class, dev_num);
	class_destroy(sc_class);
	cdev_del(&sc_cdev);
	unregister_chrdev_region(dev_num, 1);
	pr_info("unloaded\n");
}

module_init(sc_init);
module_exit(sc_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivang Sharma");
MODULE_DESCRIPTION("Simple in-memory character device driver");
