ccflags-$(CONFIG_DEBUG_GICV3) := -DDEBUG

obj-y := irq-gicv3.o irq-gic-common.o irq-gicv3-test.o
obj-$(CONFIG_GICV3_ITS) += gicv3_its.o
obj-$(CONFIG_CMD_HWTEST) += hwtest.o
