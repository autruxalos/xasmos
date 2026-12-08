# XASMOS

XASMOS is an exokernel for amd64, written in C and NASM, with REXX tooling. It boots through UEFI and legacy BIOS with the same kernel, and runs an interactive ring-3 shell. Its goal is to give applications direct control over hardware resources, with the kernel enforcing ownership rather than abstracting it away.

Licensed under the GNU General Public License v3.0 or later. See [LICENSE](LICENSE). The name and logo are covered by [TRADEMARK.md](TRADEMARK.md).

## Status

Version 0.06, early development. The system boots on emulated hardware (QEMU with OVMF for UEFI, and a legacy BIOS image) and runs the shell `XASMOS Shell 0.06`. Many subsystems are incomplete; see [Pending](#pending) and [Roadmap](#roadmap).

## Components

| Component | Path | Role |
|---|---|---|
| exord | `source/arch/amd64/boot/exord/` | Bootloaders: `efi/` (UEFI) and `bios/` (legacy: MBR, stage 2, trampoline) |
| xeret | `source/arch/amd64/kernel/xeret/` | Kernel: memory, paging, interrupts, processes, tokens, syscalls |
| init | `source/arch/amd64/init/exit/` | Boot policy stage (`stage_volumes`): volumes, roots, service launch. Pending migration to `init.exb` |
| user | `source/arch/amd64/user/` | Ring-3 ABI and programs: shell `xsh` (`.exb`), `serviceexfs`, `serviceauxlad`, `y` |
| drivers | `source/arch/amd64/drivers/` | PCI, NVMe, xHCI, AHCI, IDE, e1000, HDA, USB HID and mass storage |
| core | `source/core/` | Portable modules: EXFS, block layer, device registry, ExB loader, queues, crypto |
| kerncall | `source/kerncall/include/` | Shared contracts: `xabi.h` (kernel/user ABI), `boot_info.h` (boot handoff), `boot_frames.h` |

The portable code in `source/core/` does not depend on the architecture and is compiled and tested on the host.

## Boot contract

Both loaders write the same `XeretHandoff` (`source/kerncall/include/boot_info.h`). The kernel does not know which loader called it; the `origin` field only selects the banner. The kernel no longer includes any UEFI type header.

- **UEFI:** the handoff memory map uses firmware descriptors; the framebuffer comes from GOP.
- **BIOS:** E820 is collected in real mode and converted to the same descriptors. There is no framebuffer yet (VESA is pending), so the console is serial COM1.

## Volumes and storage

- `|dev|rd0` is a 64 MiB boot volume made of allocator frames, outside the kernel image.
- `|dev|nd0` is the system NVMe disk, exposed when present.
- Disk images for test controllers are created with `make -f make/amd64/uefi.mk disks`: `xasmos.img` (NVMe), `xasmos-ide.img`, `xasmos-xhci.img`, `xasmos-serial.img`. All are 64 MiB of zeros.
- EXFS is the filesystem. It is currently served by `serviceexfs.exb`, with a local fallback table in the shell when the service does not answer.

## Shell commands

| Command | Status |
|---|---|
| `ver` | Lists the directives |
| `whoami`, `xent`, `whereami` | Identity and location |
| `sysinfo` | System data: frames total/used/free, tokens held, owner id |
| `exofetch` | Logo and a short summary |
| `list [path]` | Lists nodes; falls back to the local table if the service does not reply |
| `form -file\|-dir <path>` | Creates a node |
| `read`, `write`, `remove`, `stat`, `hexdump` | Operate on EXFS nodes. Without an argument they print their usage |
| `install`, `format`, `mount`, `unmount`, `sync` | EXFS operations (`format`, `mount`, `unmount`, `sync` need sprusr) |
| `sprusr` | Switches to the privileged user |
| `mem`, `tokens` | Memory and token information |
| `run [name]` | Lists embedded images; launching through `init` is pending |
| `clear`, `echo`, `halt` | Utilities |

## What works

- UEFI and legacy BIOS boot with the same kernel and handoff contract.
- Physical memory management, per-process address spaces, tokens, budgets, endpoints and revocation.
- Shell `0.06` as a ring-3 `.exb` program, with text in English.
- PS/2 keyboard input (UEFI and BIOS) and serial console (BIOS).
- Framebuffer console on UEFI, with an 8x16 font written by hand (`xfont8x16.h`).
- PCI enumeration; polled NVMe storage.
- EXFS with directories, extents, copy-on-write commits and byte-range I/O (host tests).

## What is not finished

- Token checks on console I/O: `XSYS_WRITE` and `XSYS_READLINE` currently accept tokens the caller does not own.
- VESA framebuffer on BIOS.
- AHCI and USB mass storage do not identify their disks yet; the IDE driver does not detect the test disk.
- USB HID and xHCI are partially wired; the boot path does not depend on them.
- Persistent storage for the group map and superblock v3 in the kernel build.
- Graphical environment.
- PS3 target, which exists as build fragments only.

## Pending

- Validate the console token in `XSYS_WRITE` and `XSYS_READLINE`.
- Exokernel veracity test `tests/arch/amd64/rogue/`: a ring-3 program that attempts four unauthorized actions and must exit with code 0.
- Move the boot policy out of `init/exit/stage_volumes.c` into `init.exb` (F5): formatting and root distribution.
- Launch programs through `init`; add the `nvme`, `pci` and `ubicate` commands.
- Remove the legacy shell `apps/xsh` (superseded by `source/arch/amd64/user/xsh`).
- Finish the `source/arch/amd64/user` move in every build fragment.
- Keep the generated `xsh_exb.h` in sync with `make -f make/amd64/uefi.mk shell`.

## Building

Requirements:

<<<<<<< HEAD
- `clang` with the `x86-64` target
- `lld-link`
- `make`
- `rexx (regina)`
- `mtools`
=======
- `clang` with the `x86-64` target and `ld.lld`
- `make` (GNU make)
- `rexx` (`regina` on Arch, `rexx` on OpenBSD)
- `mtools` (for the ESP image)
- OVMF firmware for UEFI tests
- QEMU for running

Common targets:
>>>>>>> exo/core

```sh
make -f make/amd64/uefi.mk shell                 # shell .exb and embedded blob
make efi OVMF=/usr/share/edk2/x64/OVMF_CODE.4m.fd # UEFI loader and kernel
make -f make/amd64/uefi.mk build/amd64-uefi/esp.img OVMF=/usr/share/edk2/x64/OVMF_CODE.4m.fd
make -f make/amd64/uefi.mk disks                  # test disk images
make -f make/amd64/bios.mk bios                   # legacy BIOS boot image
make host-tests                                   # host tests for portable modules
```

Build order matters: rebuild `shell` before `efi` and `bios` whenever `source/arch/amd64/user/` changes, and remove `stage_volumes.o` so the new blob is embedded.

## Running in QEMU

UEFI, with a window:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512M -accel tcg \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/edk2/x64/OVMF_CODE.4m.fd \
  -drive if=pflash,format=raw,file=build/amd64-uefi/OVMF_VARS.fd \
  -drive format=raw,file=build/amd64-uefi/esp.img \
  -drive file=xasmos.img,format=raw,if=none,id=nvm -device nvme,drive=nvm,serial=xasmos \
  -drive file=xasmos-ide.img,format=raw,if=ide,index=1 \
  -serial stdio
```

Legacy BIOS, over serial:

```sh
qemu-system-x86_64 -machine pc -cpu qemu64 -m 512M -accel tcg \
  -drive file=build/amd64-bios/xasmos-bios-boot.img,format=raw,if=ide,index=0 \
  -drive file=xasmos.img,format=raw,if=none,id=nvm -device nvme,drive=nvm,serial=xasmos \
  -serial stdio
```

The NVMe serial must be `xasmos`: the storage layer refuses to write to other disks.

## Tests

Host tests for the portable modules, with sanitizers:

```sh
gcc -std=c11 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -Wpedantic \
  -Isource/core/blk -Isource/core/exfs tests/core/exfs/exfs_test.c \
  source/core/exfs/exfs.c source/core/exfs/gmap.c source/core/exfs/sb.c \
  source/core/blk/blk.c -o /tmp/exfs_test && /tmp/exfs_test
```

Equivalent commands exist for `tests/core/exfs/gmap_test.c`, `sb_test.c`, `tests/core/dev/dev_test.c` and `tests/core/blk/blk_test.c`. Architecture tests (`make exo-check`) are red by design until the pending items above are closed.

## Repository layout
make/ build fragments per architecture and boot method
source/
arch/amd64/ architecture code
boot/exord/efi/ UEFI loader
boot/exord/bios/ legacy BIOS loader (MBR, stage 2, trampoline)
kernel/xeret/ kernel
init/exit/ boot policy stage (to move to init.exb)
user/ ring-3 ABI, shell, services
drivers/ hardware drivers
core/ portable modules (exfs, blk, dev, exb, xqueue, crypto)
kerncall/include/ shared contracts (xabi.h, boot_info.h, boot_frames.h)
tests/ host and architecture tests
tools/exb/ .exb packaging (exbpack.rexx, embed.rexx)
tools/font/ font generator (normalize_xheight.rexx)


## Roadmap

The project is organized in versions. The current plan is:

- 0.06: boot on UEFI and BIOS with the same kernel; shell as a ring-3 program; token-checked console; exokernel veracity test; persistent storage with the new filesystem; USB keyboard and storage.
- 0.07: framebuffer Y display server (VESA on BIOS included).
- 0.08: window manager and desktop environment.
- 0.11: GPU driver work.

These are targets, not promises, and they may change.

## Contributing

Contributions are welcome. By submitting a change you agree that it is licensed under the GPL v3 or later, the same as the rest of the project. Please run the host tests before submitting.

## Authors

- Autruxalos, project author.
- Nishuxzd (hiliangomez7-sys), first contributor.
