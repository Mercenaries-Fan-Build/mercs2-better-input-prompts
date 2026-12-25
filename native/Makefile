# Builds ../src/better_input_prompts.asi. Needs 32-bit MinGW (macOS: brew install mingw-w64). The pinned
# m2-sdk release is fetched on the first build.
SDK_VERSION := $(shell awk -F'"' '/^SDK_VERSION=/ {print $$2}' ../scripts/fetch-sdk.sh)
SDK_MK      := ../.sdk/$(SDK_VERSION)/sdk.mk
.DEFAULT_GOAL := all
-include $(SDK_MK)

$(SDK_MK):
	cd .. && scripts/fetch-sdk.sh

TARGET = ../src/better_input_prompts.asi
SRCS   = src/main.c src/resolve.c src/text.c

.PHONY: all verify test clean
all: $(TARGET)

$(TARGET): $(SRCS) $(wildcard src/*.h) $(SDK_MK)
	i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -shared -static-libgcc $(M2_CFLAGS) -o $@ $(SRCS) $(M2_LDFLAGS) -lkernel32

# The plugin only loads if it is 32-bit and binds to the shared m2-sdk.dll.
verify: $(TARGET)
	@i686-w64-mingw32-objdump -f $(TARGET) | grep "file format pei-i386"
	@i686-w64-mingw32-objdump -p $(TARGET) | grep "DLL Name: m2-sdk.dll"

# The icon rules on this machine. EXES="a.exe b.exe" also checks them against unpacked game images.
test:
	mkdir -p build
	$(CC) -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc -o build/resolve_test tests/resolve_test.c src/resolve.c
	build/resolve_test ../src/icons $(EXES)

clean:
	rm -rf $(TARGET) build
