AS := as
LD := ld
CC := gcc
CXX := g++
CARGO := cargo

BUILD := build

COMMON := -ffreestanding -fno-stack-protector -fno-pic -fno-pie -O2 -Wall -Wextra
CFLAGS64 := -m64 $(COMMON) -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=small
CFLAGS32 := -m32 -march=i686 -mno-80387 -mno-mmx -mno-sse $(COMMON)
CXXFLAGS := -fno-exceptions -fno-rtti

FULL64_C := main vga idt keyboard pit shell apps stardard activation serial mem lib ata fat16 ipc srv_fs
LIGHT_C := main vga idt keyboard pit shell apps stardard activation serial mem lib
ULTRA_C := main vga idt keyboard pit serial mem lib activation ata fat16 ipc srv_fs gfx rtc

F64_COBJS := $(addprefix $(BUILD)/f64/kernel/,$(addsuffix .o,$(FULL64_C)))
F64_SOBJS := $(BUILD)/f64/kernel/entry.o $(BUILD)/f64/kernel/isr.o
F64_XOBJS := $(BUILD)/f64/kernel/cpp/remind.o

L64_COBJS := $(addprefix $(BUILD)/l64/kernel/,$(addsuffix .o,$(LIGHT_C)))
L64_SOBJS := $(BUILD)/l64/kernel/entry.o $(BUILD)/l64/kernel/isr.o

L32_COBJS := $(addprefix $(BUILD)/l32/kernel/,$(addsuffix .o,$(LIGHT_C)))
L32_SOBJS := $(BUILD)/l32/kernel/entry32.o $(BUILD)/l32/kernel/isr32.o

U64_COBJS := $(addprefix $(BUILD)/u64/kernel/,$(addsuffix .o,$(ULTRA_C)))
U64_SOBJS := $(BUILD)/u64/kernel/entry.o $(BUILD)/u64/kernel/isr.o

all: gomios.img gomios-light64.img gomios-light32.img gomios-ultra64.img

# --- 64-bit objects ---

$(F64_COBJS): $(BUILD)/f64/kernel/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS64) -c $< -o $@

$(F64_XOBJS): $(BUILD)/f64/kernel/cpp/%.o: kernel/cpp/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CFLAGS64) -Ikernel -c $< -o $@

$(F64_SOBJS) $(L64_SOBJS): $(BUILD)/f64/kernel/%.o: kernel/%.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(L64_COBJS): $(BUILD)/l64/kernel/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS64) -DW12_LIGHT -c $< -o $@

$(BUILD)/l64/kernel/entry.o: kernel/entry.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(BUILD)/l64/kernel/isr.o: kernel/isr.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

# --- Ultra 64 objects ---

$(U64_COBJS): $(BUILD)/u64/kernel/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS64) -DW12_ULTRA -c $< -o $@

$(BUILD)/u64/kernel/entry.o: kernel/entry.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(BUILD)/u64/kernel/isr.o: kernel/isr.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(BUILD)/stage2_ultra.bin: boot/stage2_ultra.S
	@mkdir -p $(BUILD)
	$(AS) --32 -o $(BUILD)/stage2_ultra.o $<
	$(LD) -m elf_i386 -Ttext=0x8000 -e _stage2 --oformat binary \
	      -o $@ $(BUILD)/stage2_ultra.o

# --- 32-bit objects ---

$(L32_COBJS): $(BUILD)/l32/kernel/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS32) -DW12_LIGHT -c $< -o $@

$(L32_SOBJS): $(BUILD)/l32/kernel/%.o: kernel/%.S
	@mkdir -p $(dir $@)
	$(AS) --32 -o $@ $<

# --- boot stages ---

$(BUILD)/stage1.bin: boot/stage1.S
	@mkdir -p $(BUILD)
	$(AS) --32 -o $(BUILD)/stage1.o $<
	$(LD) -m elf_i386 -Ttext=0x7C00 -e _stage1 --oformat binary \
	      -o $@ $(BUILD)/stage1.o

$(BUILD)/stage2.bin: boot/stage2.S
	@mkdir -p $(BUILD)
	$(AS) --32 -o $(BUILD)/stage2.o $<
	$(LD) -m elf_i386 -Ttext=0x8000 -e _stage2 --oformat binary \
	      -o $@ $(BUILD)/stage2.o

$(BUILD)/stage2_32.bin: boot/stage2_32.S
	@mkdir -p $(BUILD)
	$(AS) --32 -o $(BUILD)/stage2_32.o $<
	$(LD) -m elf_i386 -Ttext=0x8000 -e _stage2 --oformat binary \
	      -o $@ $(BUILD)/stage2_32.o

# --- kernels ---

$(BUILD)/kernel64.elf: $(F64_COBJS) $(F64_XOBJS) $(F64_SOBJS) kernel/kernel.ld
	$(CXX) -m64 -nostdlib -no-pie -Wl,-n,-T,kernel/kernel.ld -o $@ $(F64_COBJS) $(F64_XOBJS) $(F64_SOBJS) -lgcc

$(BUILD)/kernel-l64.elf: $(L64_COBJS) $(L64_SOBJS) kernel/kernel.ld
	$(CC) -m64 -nostdlib -no-pie -Wl,-n,-T,kernel/kernel.ld -o $@ $(L64_COBJS) $(L64_SOBJS) -lgcc

$(BUILD)/kernel-l32.elf: $(L32_COBJS) $(L32_SOBJS) kernel/kernel32.ld
	$(CC) -m32 -nostdlib -no-pie -Wl,-n,-T,kernel/kernel32.ld -o $@ $(L32_COBJS) $(L32_SOBJS)

$(BUILD)/kernel64.bin: $(BUILD)/kernel64.elf
	objcopy -O binary $< $@

$(BUILD)/kernel-l64.bin: $(BUILD)/kernel-l64.elf
	objcopy -O binary $< $@

$(BUILD)/kernel-l32.bin: $(BUILD)/kernel-l32.elf
	objcopy -O binary $< $@

$(BUILD)/kernel-u64.elf: $(U64_COBJS) $(U64_SOBJS) kernel/kernel.ld
	$(CC) -m64 -nostdlib -no-pie -Wl,-n,-T,kernel/kernel.ld -o $@ $(U64_COBJS) $(U64_SOBJS) -lgcc

$(BUILD)/kernel-u64.bin: $(BUILD)/kernel-u64.elf
	objcopy -O binary $< $@

# --- images ---

gomios.img: $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel64.bin
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml -- \
	    $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel64.bin $@

gomios-light64.img: $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel-l64.bin
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml -- \
	    $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel-l64.bin $@

gomios-light32.img: $(BUILD)/stage1.bin $(BUILD)/stage2_32.bin $(BUILD)/kernel-l32.bin
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml -- \
	    $(BUILD)/stage1.bin $(BUILD)/stage2_32.bin $(BUILD)/kernel-l32.bin $@

gomios-ultra64.img: $(BUILD)/stage1.bin $(BUILD)/stage2_ultra.bin $(BUILD)/kernel-u64.bin
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml -- \
	    $(BUILD)/stage1.bin $(BUILD)/stage2_ultra.bin $(BUILD)/kernel-u64.bin $@

$(BUILD)/gomiosdata.img:
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml --bin mkdata -- \
	    $@ "README.TXT" "W12 data disk. FAT16 works." \
	    "NOTES.TXT" "the OS that stays out of your way"

# --- run / test ---

run: gomios.img $(BUILD)/gomiosdata.img
	qemu-system-x86_64 -drive format=raw,file=gomios.img \
	    -drive format=raw,file=$(BUILD)/gomiosdata.img

runheadless: gomios.img $(BUILD)/gomiosdata.img
	qemu-system-x86_64 -drive format=raw,file=gomios.img \
	    -drive format=raw,file=$(BUILD)/gomiosdata.img \
	    -display none -serial stdio

runlight64: gomios-light64.img
	qemu-system-x86_64 -drive format=raw,file=gomios-light64.img \
	    -display none -serial stdio

runlight32: gomios-light32.img
	qemu-system-i386 -drive format=raw,file=gomios-light32.img \
	    -display none -serial stdio

runultra: gomios-ultra64.img
	qemu-system-x86_64 -drive format=raw,file=gomios-ultra64.img

test:
	@mkdir -p $(BUILD)
	$(CC) -Ikernel -fno-builtin -ffreestanding -Wall -Wextra -O2 -o $(BUILD)/test_all \
	    tests/test_all.c kernel/mem.c kernel/lib.c kernel/fat16.c
	$(BUILD)/test_all

# --- distributable ZIP archives ---
GOMIOS_VER := 0.4-early-access

dist: all
	@mkdir -p dist
	@printf 'Gomios OS Light 32 ($(GOMIOS_VER))\n\nZapis: dd if=gomios-light32.img of=/dev/sdX bs=1M\nili Rufus / balenaEtcher (DD mode), BIOS Legacy/CSM.\n\nMinimum: 32-bit x86 CPU, 128 MB RAM, PS/2 keyboard.\nFirst boot asks for a promo code (gift card).\n' > dist/INSTALL-LIGHT32.txt
	@printf 'Gomios OS Light 64 ($(GOMIOS_VER))\n\nZapis: dd if=gomios-light64.img of=/dev/sdX bs=1M\nili Rufus / balenaEtcher (DD mode), BIOS Legacy/CSM.\n\nMinimum: 64-bit x86 CPU, 512 MB RAM, PS/2 keyboard.\nFirst boot asks for a promo code (gift card).\n' > dist/INSTALL-LIGHT64.txt
	@printf 'Gomios OS Full 64 ($(GOMIOS_VER))\n\nZapis: dd if=gomios.img of=/dev/sdX bs=1M\nili Rufus / balenaEtcher (DD mode), BIOS Legacy/CSM.\n\nMinimum: 64-bit x86 CPU, 512 MB RAM, ATA disk optional.\nFirst boot asks for a promo code (gift card).\n' > dist/INSTALL-FULL64.txt
	@printf 'Gomios OS Ultra 64 ($(GOMIOS_VER))\n\nZapis: dd if=gomios-ultra64.img of=/dev/sdX bs=1M\nili Rufus / balenaEtcher (DD mode), BIOS Legacy/CSM.\n\nMinimum: 64-bit CPU, 8 GB RAM (checked at boot; refuses less),\ngraphics tested in QEMU/Bochs.\nFirst boot asks for a promo code (gift card).\n' > dist/INSTALL-ULTRA64.txt
	@printf 'Gomios OS Dual USB ($(GOMIOS_VER))\n\nOne flash drive, two systems: a boot menu offers\n  Gomios/Linux  - Linux 6.12 kernel + busybox (real-program compatibility)\n  Gomios        - our own kernel (own boot chain, promo activation)\n\nZapis: gunzip gomios-dual.img.gz, then\ndd if=gomios-dual.img of=/dev/sdX bs=1M\nor Rufus / balenaEtcher (DD mode), BIOS Legacy/CSM.\nAt the boot: prompt press Enter for Gomios/Linux\ntype gomios and Enter for the own-kernel Gomios.\n\nMinimum (Linux entry): 64-bit x86 CPU, 256 MB RAM.\nMinimum (Gomios entry): 64-bit x86 CPU, 512 MB RAM.\nFirst boot of Gomios asks for a promo code (gift card).\n' > dist/INSTALL-DUAL.txt
	cd dist && rm -f *.zip && zip -q -j gomios-light32.zip ../gomios-light32.img INSTALL-LIGHT32.txt && zip -q -j gomios-light64.zip ../gomios-light64.img INSTALL-LIGHT64.txt && zip -q -j gomios-full64.zip ../gomios.img INSTALL-FULL64.txt && zip -q -j gomios-ultra64.zip ../gomios-ultra64.img INSTALL-ULTRA64.txt && zip -q -j gomios-dual.zip gomios-dual.img.gz INSTALL-DUAL.txt && zip -q -j gomios-plus-windows.zip gomios-plus-windows.img.gz INSTALL-PLUSWIN.txt
	@echo "dist ready: dist/*.zip"



clean:
	rm -rf $(BUILD) gomios.img gomios-light64.img gomios-light32.img gomios-ultra64.img

.PHONY: all run runheadless runlight64 runlight32 runultra test clean
