.PHONY: clean all run debug

all:
	$(MAKE) -C user/ all VERBOSE=$(VERBOSE)
	$(MAKE) -C kernel/ kernel.bin VERBOSE=$(VERBOSE)

run: clean all
	/usr/bin/qemu-system-i386 -machine q35 -m 256 -kernel kernel/kernel.bin $(QEMU_OPTS)

debug: clean all
	$(MAKE) run QEMU_OPTS="-S -s"

clean:
	$(MAKE) clean -C kernel/
	$(MAKE) clean -C user/
