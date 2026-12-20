CLANG ?= clang
LLD   ?= ld.lld
# make/shell.mk: xsh.exb se compila desde source/arch/amd64/user/xsh y se embebe igual
# en UEFI y BIOS. memcpy/memset vienen de xerlibc, compilada sin conversion de
# bucles a llamadas (si no, memcpy se llamaria a si misma).
LD_EXB ?= ld.lld
REXX   ?= rexx

CLANG_FLAGS_USER := --target=x86_64-linux-gnu -O2 -fcf-protection=none \
  -fno-asynchronous-unwind-tables -fno-unwind-tables -ffreestanding \
  -fno-stack-protector -fPIE -mno-red-zone -mno-sse -mno-mmx -mno-avx

SHELL_INC := -isystem $(CLANG_RES)/include -I$(SRC_DIR)/kerncall/include \
  -I$(SRC_DIR)/arch/amd64/user/include -I$(SRC_DIR)/arch/amd64/user/include/arch/amd64 -I$(SRC_DIR)/arch/amd64/user/xsh
SHELL_SRC := $(wildcard $(SRC_DIR)/arch/amd64/user/xsh/*.c)
SHELL_MEM := $(BUILD)/user/xerlibc_mem.o
SHELL_OBJ := $(BUILD)/user/xsh.o
SHELL_ELF := $(BUILD)/user/xsh.elf
SHELL_EXB := $(BUILD)/user/xsh.exb
SHELL_HDR := $(SRC_DIR)/arch/amd64/user/include/xsh_exb.h

$(SHELL_MEM): $(SRC_DIR)/core/xerlibc/src/mem.c make/shell.mk
	@mkdir -p $(dir $@)
	clang $(CLANG_FLAGS_USER) -fno-builtin -mllvm -disable-loop-idiom-all \
	  -isystem $(CLANG_RES)/include -I$(SRC_DIR)/core/xerlibc/include -c $< -o $@

$(SHELL_OBJ): $(SHELL_SRC) make/shell.mk
	@mkdir -p $(dir $@)
	clang $(CLANG_FLAGS_USER) $(SHELL_INC) -c $(SHELL_SRC) -o $@

$(SHELL_ELF): $(SHELL_OBJ) $(SHELL_MEM) $(SRC_DIR)/arch/amd64/autruxal/xent.ld
	$(LD_EXB) -nostdlib -static -T $(SRC_DIR)/arch/amd64/autruxal/xent.ld -e _start $(SHELL_OBJ) $(SHELL_MEM) -o $@

$(SHELL_EXB): $(SHELL_ELF) tools/exb/exbpack.rexx
	$(REXX) tools/exb/exbpack.rexx elf2exb $< $@

$(SHELL_HDR): $(SHELL_EXB) tools/exb/embed.rexx
	$(REXX) tools/exb/embed.rexx $(SHELL_EXB) $@ g_xsh_exb

shell: $(SHELL_HDR)
	@sha512sum $(SHELL_EXB)

.PHONY: shell

ROGUE_SRC := tests/arch/amd64/rogue/rogue_prog.c
ROGUE_OBJ := $(BUILD)/user/rogue.o
ROGUE_ELF := $(BUILD)/user/rogue.elf
ROGUE_EXB := $(BUILD)/user/rogue.exb
ROGUE_HDR := tests/arch/amd64/rogue/rogue_exb.h

$(ROGUE_OBJ): $(ROGUE_SRC) make/shell.mk
	@mkdir -p $(dir $@)
	clang $(CLANG_FLAGS_USER) $(SHELL_INC) -c $(ROGUE_SRC) -o $@

$(ROGUE_ELF): $(ROGUE_OBJ) $(SHELL_MEM) $(SRC_DIR)/arch/amd64/autruxal/xent.ld
	$(LD_EXB) -nostdlib -static -T $(SRC_DIR)/arch/amd64/autruxal/xent.ld -e _start $(ROGUE_OBJ) $(SHELL_MEM) -o $@

$(ROGUE_EXB): $(ROGUE_ELF) tools/exb/exbpack.rexx
	$(REXX) tools/exb/exbpack.rexx elf2exb $< $@

$(ROGUE_HDR): $(ROGUE_EXB) tools/exb/embed.rexx
	$(REXX) tools/exb/embed.rexx $(ROGUE_EXB) $@ g_rogue_exb

rogue: $(ROGUE_HDR)
.PHONY: rogue
