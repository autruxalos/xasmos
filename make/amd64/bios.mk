.PHONY: all bios bios-run clean

BUILD ?= build/amd64-bios
# make/amd64/bios.mk
BUILD      := build/amd64-bios
SRC_DIR    := source
DISK       := xasmos.img
BOOT_IMG := $(BUILD)/xasmos-bios-boot.img
BIOS_IMG   := $(BUILD)/xasmos-bios.img
STAGE12_LD := $(SRC_DIR)/arch/amd64/boot/exord/bios/stage12.ld
BIOS_LD    := $(SRC_DIR)/arch/amd64/boot/exord/bios/bios.ld
ACCEL      ?= $(shell if [ -w /dev/kvm ]; then echo kvm; elif [ -w /dev/nvmm ]; then echo nvmm; else echo tcg; fi)
CLANG_RES  ?= $(if $(wildcard third_party/clang-res/21/include),third_party/clang-res/21,$(shell clang -print-resource-dir 2>/dev/null))

SRCS := \
	arch/amd64/kernel/xeret/main.c \
	arch/amd64/kernel/xeret/fb_console.c \
	arch/amd64/kernel/xeret/serial.c \
	arch/amd64/kernel/xeret/idt.c \
	arch/amd64/kernel/xeret/kbd.c \
	arch/amd64/kernel/xeret/kernel_lib.c \
	arch/amd64/kernel/xeret/gdt.c \
	arch/amd64/kernel/xeret/lapic.c \
	arch/amd64/kernel/xeret/proc.c \
	arch/amd64/kernel/xeret/sys.c \
	core/exo/ring/xring.c \
	core/exo/ring/xring_table.c \
	core/exo/mem/owner.c \
	core/exo/mem/derive_call.c \
	core/exo/mem/endpoint.c \
	core/exo/ring/xring_boot.c \
	arch/amd64/kernel/xeret/load_amd64.c \
	core/exo/mem/physical.c \
	arch/amd64/kernel/xeret/mem/paging.c \
	core/exo/mem/token_ledger.c \
	arch/amd64/drivers/pci/pci.c \
	arch/amd64/init/exit/exit.c \
	arch/amd64/init/exit/stage_volumes.c \
	arch/amd64/apps/xsh/core/shell.c \
	arch/amd64/apps/xsh/utils/form.c \
	arch/amd64/apps/xsh/utils/remove.c \
	arch/amd64/apps/xsh/utils/echo.c \
	arch/amd64/apps/xsh/utils/mem.c \
	arch/amd64/apps/xsh/utils/tokens.c \
	arch/amd64/apps/xsh/utils/stat.c \
	arch/amd64/apps/xsh/utils/hexdump.c \
	arch/amd64/apps/xsh/utils/run.c \
	arch/amd64/apps/xsh/utils/pci.c \
	arch/amd64/apps/xsh/utils/nvme.c \
	arch/amd64/apps/xsh/utils/fs/mount.c \
	arch/amd64/apps/xsh/utils/fs/unmount.c \
	arch/amd64/apps/xsh/utils/fs/format.c \
	arch/amd64/apps/xsh/utils/fs/sync.c \
	arch/amd64/apps/xsh/utils/fs/install.c \
	arch/amd64/apps/xsh/images/images.c \
	arch/amd64/drivers/storage/nvme/nvme.c \
	arch/amd64/drivers/storage/nvme/nvme_xq.c \
	arch/amd64/drivers/storage/nvme/nvme_q.c \
	arch/amd64/drivers/storage/storage.c \
	arch/amd64/drivers/storage/ahci/ahci_q.c \
	arch/amd64/drivers/storage/ahci/ahci.c \
	arch/amd64/drivers/storage/ide/ide_q.c \
	arch/amd64/drivers/storage/ide/ide.c \
	arch/amd64/drivers/usb/xhci/xhci_q.c \
	arch/amd64/drivers/usb/xhci/xhci.c \
	arch/amd64/drivers/usb/storage/usb_msc_q.c \
	arch/amd64/drivers/usb/storage/usb_msc.c \
	arch/amd64/drivers/usb/hid/usb_hid.c \
	arch/amd64/drivers/usb/hid/usb_hid_q.c \
	arch/amd64/drivers/net/e1000/e1000.c \
	arch/amd64/drivers/net/e1000/e1000_q.c \
	arch/amd64/drivers/audio/hda/hda.c \
	arch/amd64/drivers/audio/hda/hda_q.c \
	arch/amd64/drivers/iommu/ivrs_q.c \
	arch/amd64/boot/exord/bios/bios_handoff.c \
	arch/amd64/boot/exord/bios/bios_boot.c \
	core/xerlibc/src/mem.c \
	core/xerlibc/src/str.c \
	core/xerlibc/src/fmt.c \
	core/blk/blk.c \
	core/blk/part.c \
	core/blk/md0.c \
	core/blk/ramdisk.c \
	core/blk/boot_frames.c \
	core/dev/dev.c \
	core/irq/irqvec.c \
	core/xqueue/xqueue.c \
	core/exfs/exfs.c \
	core/exfs/gmap.c \
	core/exfs/sb.c \
	core/exfs/path.c \
	core/exfs/exfs.c \
	core/exfs/gmap.c \
	core/exfs/sb.c \
	core/exfs/path.c \
	core/exfs/exfs.c \
	core/exfs/gmap.c \
	core/exfs/sb.c \
	core/exfs/path.c \
	core/exb/exb.c \
	core/exb/load.c

OBJS := $(SRCS:%.c=$(BUILD)/obj/%.o)

INCLUDES := \
	-Isource/user/include \
	\
	-I$(SRC_DIR)/arch/amd64/apps/services \
	-I$(SRC_DIR)/arch/amd64/apps/xsh/images \
	-I$(SRC_DIR)/arch/amd64/apps/xsh/utils \
	-I$(SRC_DIR)/arch/amd64/boot/exord/bios \
	\
	-I$(SRC_DIR)/arch/amd64/drivers/audio/hda \
	-I$(SRC_DIR)/arch/amd64/drivers/iommu \
	-I$(SRC_DIR)/arch/amd64/drivers/net/e1000 \
	-I$(SRC_DIR)/arch/amd64/drivers/pci \
	-I$(SRC_DIR)/arch/amd64/drivers/storage \
	-I$(SRC_DIR)/arch/amd64/drivers/storage/ahci \
	-I$(SRC_DIR)/arch/amd64/drivers/storage/ide \
	-I$(SRC_DIR)/arch/amd64/drivers/storage/nvme \
	-I$(SRC_DIR)/arch/amd64/drivers/usb/hid \
	-I$(SRC_DIR)/arch/amd64/drivers/usb/storage \
	-I$(SRC_DIR)/arch/amd64/drivers/usb/xhci \
	-I$(SRC_DIR)/arch/amd64/include \
	-I$(SRC_DIR)/arch/amd64/init/exit \
	-I$(SRC_DIR)/arch/amd64/kernel/xeret \
	-I$(SRC_DIR)/core/exo/include \
	-I$(SRC_DIR)/core/blk \
	-I$(SRC_DIR)/core/crypto \
	-I$(SRC_DIR)/core/dev \
	-I$(SRC_DIR)/core/exfs \
	-I$(SRC_DIR)/core/irq \
	-I$(SRC_DIR)/core/xerlibc/include \
	-I$(SRC_DIR)/core/xqueue \
	-I$(SRC_DIR)/kerncall/include -I$(SRC_DIR)/user/include \
	-Itests/arch/amd64 \
	-Itests/core/xtok \
	-Itests/core/xtok/stubs

CFLAGS := -target x86_64-pc-win32-elf -ffreestanding -fshort-wchar -isystem $(CLANG_RES)/include \
	-mno-red-zone -mno-sse -mno-sse2 -mno-avx -mno-mmx -fno-stack-protector -fno-stack-check -O2 $(INCLUDES)
BOOT16_CFLAGS := -target i686-unknown-none-elf -m16 -ffreestanding -fno-pic -fno-stack-protector -Os

$(BUILD)/obj/core/xerlibc/src/%.o: CFLAGS += -fno-builtin -mllvm -disable-loop-idiom-all

all: $(BOOT_IMG) $(DISK)
bios: $(BOOT_IMG) $(DISK)

$(BUILD)/obj/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	clang $(CFLAGS) -c $< -o $@

BIOS_SRC := $(SRC_DIR)/arch/amd64/boot/exord/bios

$(BUILD)/mbr.bin: $(BIOS_SRC)/boot.S | $(BUILD)
	clang -target i686-unknown-none-elf -c $(BIOS_SRC)/boot.S -o $(BUILD)/boot.o
	ld -m elf_i386 --oformat=binary -Ttext=0x7C00 $(BUILD)/boot.o -o $@
	test "$$(wc -c < $@)" -eq 512 || { echo 'mbr.bin debe medir 512 bytes'; exit 1; }

$(BUILD)/kentry.o: $(BIOS_SRC)/kentry.S | $(BUILD)
	clang -target x86_64-unknown-elf -c $< -o $@

$(BUILD)/kern.bin: $(BUILD)/kentry.o $(OBJS) $(BIOS_LD)
	ld -m elf_x86_64 --oformat=binary -Map $(BUILD)/kern.map -T $(BIOS_LD) $(BUILD)/kentry.o $(OBJS) -o $@
	test $$(wc -c < $@) -le 1015296 || { echo 'kernel no cabe antes de LBA 2048'; exit 1; }

$(BUILD)/bios_real.o: $(BIOS_SRC)/bios_real.S | $(BUILD)
	clang -target i686-unknown-none-elf -c $< -o $@

$(BUILD)/trampoline.o: $(BIOS_SRC)/trampoline.S | $(BUILD)
	clang -target i686-unknown-none-elf -c $< -o $@

$(BUILD)/stage2.o: $(BIOS_SRC)/stage2.c $(BUILD)/kern.bin | $(BUILD)
	gcc -m16 -march=i386 -ffreestanding -fno-pic -fno-asynchronous-unwind-tables -fcf-protection=none -fno-stack-protector -mno-sse -mno-mmx -Os -Wall -DKERN_BYTES=$$(wc -c < $(BUILD)/kern.bin | tr -d ' ') -c $< -o $@

$(BUILD)/stage2.bin: $(BUILD)/stage2.o $(BUILD)/trampoline.o $(BUILD)/bios_real.o $(BIOS_SRC)/stage2.ld
	ld -m elf_i386 --oformat=binary -T $(BIOS_SRC)/stage2.ld $(BUILD)/stage2.o $(BUILD)/trampoline.o $(BUILD)/bios_real.o -o $@
	test $$(wc -c < $@) -le 32768 || { echo 'stage2 excede 32 KiB'; exit 1; }

$(BUILD):
	mkdir -p $@


$(DISK):
	dd if=/dev/zero of=$@ bs=1M count=64 status=none

$(BOOT_IMG): $(BUILD)/mbr.bin $(BUILD)/stage2.bin $(BUILD)/kern.bin
	dd if=/dev/zero of=$@ bs=1M count=2 status=none
	dd if=$(BUILD)/mbr.bin of=$@ conv=notrunc status=none
	dd if=$(BUILD)/stage2.bin of=$@ bs=512 seek=1 conv=notrunc status=none
	dd if=$(BUILD)/kern.bin of=$@ bs=512 seek=65 conv=notrunc status=none

bios-run: $(BOOT_IMG) $(DISK)
	qemu-system-x86_64 -machine pc -cpu qemu64 -m 512M \
	  -drive file=$(BOOT_IMG),format=raw,if=ide,index=0 \
	  -drive file=$(DISK),format=raw,if=none,id=nvm \
	  -device nvme,drive=nvm,serial=xasmos \
	  -serial stdio

clean:
	rm -rf $(BUILD)

