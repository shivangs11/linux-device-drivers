/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/* ioctl definitions shared by the driver and user space */
#ifndef SIMPLECHAR_IOCTL_H
#define SIMPLECHAR_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define SIMPLECHAR_IOC_MAGIC   'k'
#define SIMPLECHAR_IOC_CLEAR   _IO(SIMPLECHAR_IOC_MAGIC, 0)
#define SIMPLECHAR_IOC_GET_LEN _IOR(SIMPLECHAR_IOC_MAGIC, 1, __u32)

#endif
