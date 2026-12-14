# Makefile — LocationKeepAlive（LiveContainer tweak）
#
# 功能索引：
#   - iOS arm64 dylib 構建 : build/LocationKeepAlive.dylib（default 目標）
#   - ad-hoc 簽名          : codesign -f -s -
#   - 本機單元測試（macOS）: make test（僅測 core/ 純 C）
#
# 僅能在 macOS（Xcode toolchain）上執行；Windows 上請用 tests/run_tests.ps1（zig cc）。

TARGET   := build/LocationKeepAlive.dylib
SDKROOT  ?= $(shell xcrun --sdk iphoneos --show-sdk-path 2>/dev/null)
CC       := clang
MIN_IOS  := 15.0

CFLAGS   := -arch arm64 -isysroot $(SDKROOT) -miphoneos-version-min=$(MIN_IOS) \
            -Icore -Wall -Wextra -fobjc-arc -fvisibility=hidden
LDFLAGS  := -arch arm64 -isysroot $(SDKROOT) -miphoneos-version-min=$(MIN_IOS) \
            -dynamiclib -framework CoreLocation -framework Foundation -framework UIKit \
            -install_name @rpath/LocationKeepAlive.dylib

SRCS     := core/LKAEngine.c shell/LKADriver.m
OBJS     := $(patsubst %.c,build/%.o,$(filter %.c,$(SRCS))) \
            $(patsubst %.m,build/%.o,$(filter %.m,$(SRCS)))

.PHONY: all clean test

all: $(TARGET)

build/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -c $< -o $@

build/%.o: %.m
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	codesign --force --sign - --timestamp=none $@

# 本機（macOS）單元測試：僅編譯 core/ 純 C 核心
test:
	@mkdir -p build
	clang -std=c11 -Wall -Wextra -Werror -Icore core/LKAEngine.c tests/test_lka_engine.c -o build/test_lka_engine && ./build/test_lka_engine

clean:
	rm -rf build
