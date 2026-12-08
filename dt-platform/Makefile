obj-m += mynode.o

ARCH := arm64
CROSS_COMPILE := /home/student/rpi-buildroot-2026.08/output/host/bin/aarch64-linux-
ROOTDIR := /home/student/rpi-buildroot-2026.08/output/build/linux-custom
PWD := $(shell pwd)

default:
	$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -C $(ROOTDIR) M=$(PWD) modules

clean:
	$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -C $(ROOTDIR) M=$(PWD) clean
