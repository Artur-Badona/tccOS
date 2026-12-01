C_SOURCES = $(wildcard kernel/*.c drivers/*.c cpu/*.c libc/*.c)
HEADERS = $(wildcard kernel/*.h drivers/*.h cpu/*.h libc/*.h)

OBJ = ${C_SOURCES:.c=.o cpu/interrupt.o}

CC = gcc
CFLAGS = -m32 -ffreestanding -fno-pie -fno-pic

LDFLAGS = -m elf_i386 -Ttext 0x1000 --oformat binary

all: run

# FIXED: Replaced cat with dd for safe sector padding
os-image: boot/boot_sect.bin kernel.bin
	dd if=/dev/zero of=os-image bs=512 count=100
	dd if=boot/boot_sect.bin of=os-image conv=notrunc
	dd if=kernel.bin of=os-image seek=1 conv=notrunc

kernel.bin: kernel/kernel_entry.o ${OBJ}
	ld $(LDFLAGS) -o $@ $^

# FIXED: Now uses $(CC) and $(CFLAGS) to prevent 64-bit/PIE errors
%.o : %.c ${HEADERS}
	$(CC) $(CFLAGS) -c $< -o $@

%.o : %.asm
	nasm $< -f elf -o $@

%.bin : %.asm
	nasm $< -f bin -I 'boot/' -o $@

run: os-image
	qemu-system-i386 -nic none -drive format=raw,file=os-image


clean:
	rm -rf *.bin *.dis *.o os-image.bin *.elf
	rm -rf kernel/*.o boot/*.bin drivers/*.o boot/*.o cpu/*.o libc/*.o
