CC=arm-none-eabi-gcc
MACH=cortex-m3
TARGET_FILE=tinyrt.elf

CFLAGS= -c -mcpu=$(MACH) -mthumb -g
LDFLAGS= -mcpu=$(MACH) -mthumb -nostdlib -T linker.ld

all: startup.o kernel.o $(TARGET_FILE)

startup.o:startup.c
	$(CC) $(CFLAGS) -o $@ $^

systick.o:systick.c systick.h
	$(CC) $(CFLAGS) -o $@ $<
	
heap.o:heap.c heap.h
	$(CC) $(CFLAGS) -o $@ $<

kernel.o:kernel.c systick.h heap.h
	$(CC) $(CFLAGS) -o $@ $<

$(TARGET_FILE):startup.o systick.o heap.o kernel.o 
	$(CC) $(LDFLAGS) -o $@ $^

emulator:
	qemu-system-arm -M lm3s6965evb -cpu cortex-m3 -kernel $(TARGET_FILE) -nographic -S -gdb tcp::1234

debugger:
	gdb-multiarch -ex "set architecture arm" -ex "target remote localhost:1234" $(TARGET_FILE)

clean:
	rm -f *.o *.elf