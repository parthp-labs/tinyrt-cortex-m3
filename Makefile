CC=arm-none-eabi-gcc
MACH=cortex-m3
CFLAGS= -c -mtune=$(MACH) -mthumb
LDFLAGS= -mcpu=$(MACH) -mthumb -nostdlib -T linker.ld

all: startup.o tinyrt.elf

startup.o:startup.c
	$(CC) $(CFLAGS) -o $@ $^

tinyrt.elf:startup.o
	$(CC) $(LDFLAGS) -o $@ $^

clean:
	rm -r *.o *.elf