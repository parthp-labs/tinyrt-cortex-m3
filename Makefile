CC = arm-none-eabi-gcc
MACH = cortex-m3

BUILD_DIR = build
TARGET_FILE = $(BUILD_DIR)/tinyrt.elf

CFLAGS = -mcpu=$(MACH) -mthumb -g
CPPFLAGS = -Iinclude
LDFLAGS = -mcpu=$(MACH) -mthumb -nostdlib -T linker.ld

APP_SOURCES = $(wildcard app/*.c)
APP_OBJECTS = $(patsubst app/%.c,$(BUILD_DIR)/app_%.o,$(APP_SOURCES))


SOURCES = $(wildcard src/*.c)
OBJECTS = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES)) $(APP_OBJECTS)
DEPFILES = $(OBJECTS:.o=.d)

.PHONY: all clean emulator debugger

all: $(TARGET_FILE)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/$*.d -c $< -o $@

$(BUILD_DIR)/app_%.o: app/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -MF $(BUILD_DIR)/app_$*.d -c $< -o $@

$(TARGET_FILE): $(OBJECTS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS)

-include $(DEPFILES)

emulator: $(TARGET_FILE)
	qemu-system-arm -M lm3s6965evb -cpu cortex-m3 -kernel $(TARGET_FILE) -nographic -S -gdb tcp::1234

debugger: $(TARGET_FILE)
	gdb-multiarch -ex "set architecture arm" -ex "target remote localhost:1234" $(TARGET_FILE)

clean:
	rm -rf $(BUILD_DIR)
