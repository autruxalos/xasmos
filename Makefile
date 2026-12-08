# Makefile raíz: despachador. Cada objetivo delega en el Makefile de su arquitectura.
ARCH_MK ?= make/amd64/uefi.mk
BIOS_MK ?= make/amd64/bios.mk

.DEFAULT_GOAL := efi
.PHONY: efi qemu host-tests exo-check bios bios-run clean

efi qemu host-tests exo-check disks clean:
	$(MAKE) -f $(ARCH_MK) $@

bios:
	$(MAKE) -f $(BIOS_MK) all

bios-run:
	$(MAKE) -f $(BIOS_MK) bios-run
