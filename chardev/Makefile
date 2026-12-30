obj-m += simplechar.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all: module test_simplechar

module:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

test_simplechar: test_simplechar.c simplechar_ioctl.h
	$(CC) -Wall -Wextra -O2 -o $@ $<

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
	rm -f test_simplechar

.PHONY: all module clean
