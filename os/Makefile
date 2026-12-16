AS := as
LD := ld
CC := gcc
CXX := g++
CARGO := cargo

BUILD := build
CFLAGS := -m64 -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
          -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=small \
          -Wall -Wextra -O2
CXXFLAGS := -m64 -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
            -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mcmodel=small \
            -fno-exceptions -fno-rtti -Wall -Wextra -O2

C_SRCS := kernel/main.c kernel/vga.c kernel/idt.c kernel/keyboard.c \
          kernel/pit.c kernel/shell.c kernel/apps.c
CXX_SRCS := kernel/cpp/remind.cpp
S_SRCS := kernel/entry.S kernel/isr.S

C_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(C_SRCS))
CXX_OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(CXX_SRCS))
S_OBJS := $(patsubst %.S,$(BUILD)/%.o,$(S_SRCS))

all: w12.img

$(BUILD)/kernel/entry.o: kernel/entry.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(BUILD)/kernel/isr.o: kernel/isr.S
	@mkdir -p $(dir $@)
	$(AS) --64 -o $@ $<

$(BUILD)/kernel/cpp/%.o: kernel/cpp/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Ikernel -c $< -o $@

$(BUILD)/kernel/%.o: kernel/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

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

$(BUILD)/kernel.elf: $(C_OBJS) $(CXX_OBJS) $(S_OBJS) kernel/kernel.ld
	$(LD) -n -T kernel/kernel.ld -o $@ $(C_OBJS) $(CXX_OBJS) $(S_OBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	objcopy -O binary $< $@

w12.img: $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin
	$(CARGO) run --quiet --manifest-path tools/mkimg/Cargo.toml -- \
	    $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin $@

run: w12.img
	qemu-system-x86_64 -drive format=raw,file=w12.img

clean:
	rm -rf $(BUILD) w12.img

.PHONY: all run clean
