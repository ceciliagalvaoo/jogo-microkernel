BUILD=build
SRC=src

all: $(BUILD)/os-image.bin

$(BUILD)/boot.bin: $(SRC)/boot.asm | $(BUILD)
	nasm -f bin -D KERNEL_SECTORS=40 -o $(BUILD)/boot.bin $(SRC)/boot.asm

$(BUILD)/entry32.o: $(SRC)/entry32.asm | $(BUILD)
	nasm -f elf32 -o $(BUILD)/entry32.o $(SRC)/entry32.asm

$(BUILD)/isr.o: $(SRC)/isr.asm | $(BUILD)
	nasm -f elf32 -o $(BUILD)/isr.o $(SRC)/isr.asm

$(BUILD)/kernel.o: $(SRC)/kernel.c | $(BUILD)
	gcc -m32 -ffreestanding -fno-pic -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -nostdlib -c -o $(BUILD)/kernel.o $(SRC)/kernel.c

$(BUILD)/kernel.bin: $(BUILD)/entry32.o $(BUILD)/kernel.o $(BUILD)/isr.o $(SRC)/linker.ld | $(BUILD)
	ld -m elf_i386 -T $(SRC)/linker.ld -o $(BUILD)/kernel.elf $(BUILD)/entry32.o $(BUILD)/kernel.o $(BUILD)/isr.o
	objcopy -O binary $(BUILD)/kernel.elf $(BUILD)/kernel.bin

$(BUILD)/os-image.bin: $(BUILD)/kernel.bin
	@KSECT=$$(( ( $$(wc -c < $(BUILD)/kernel.bin) + 511 ) / 512 )); \
	echo "[Make] Kernel ocupa $$KSECT setores"; \
	nasm -f bin -D KERNEL_SECTORS=$$KSECT -o $(BUILD)/boot.bin $(SRC)/boot.asm; \
	cat $(BUILD)/boot.bin $(BUILD)/kernel.bin > $(BUILD)/os-image.bin; \
	echo "[Make] os-image.bin pronto."

run: $(BUILD)/os-image.bin
	qemu-system-i386 -fda $(BUILD)/os-image.bin

clean:
	rm -rf $(BUILD)/*

$(BUILD):
	mkdir -p $(BUILD)
