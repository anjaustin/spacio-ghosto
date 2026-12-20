BUILD ?= build
LEAN ?= lean
CFLAGS ?= -O3
FLAGS = -std=c11 -Wall -Wextra -Werror -Iinclude -Isrc $(CPPFLAGS) $(CFLAGS)
LIBS = -ldl $(LDLIBS)
MODULES = program cpu compiler reader session storage sha256 history opencl aie learning devonn
OBJECTS = $(addprefix $(BUILD)/,$(addsuffix .o,$(MODULES)))
LIB = $(BUILD)/libsg.a
SG = $(BUILD)/sg

.PHONY: demo all test check replay proofs sanitize bench gpu clean android dist
demo: $(SG)
	$(SG) demo

all: $(SG) $(LIB)

# Cross-compile only. Neither install nor run anything on a device.
ANDROID_CC ?= aarch64-linux-android34-clang
android: | $(BUILD)
	$(ANDROID_CC) $(FLAGS) src/main.c $(addprefix src/,$(addsuffix .c,$(MODULES))) -ldl -o $(BUILD)/sg-android
	$(ANDROID_CC) -std=gnu11 -O2 -Wall -Wextra -Werror research/aie_file_input/devonn.c -ldl -o $(BUILD)/devonn

$(BUILD):
	mkdir -p "$@"

$(BUILD)/%.o: src/%.c src/internal.h include/sg.h | $(BUILD)
	$(CC) $(FLAGS) -c $< -o $@

$(BUILD)/opencl.o: src/route.cl.h

$(LIB): $(OBJECTS) Makefile
	$(RM) $@.tmp
	ZERO_AR_DATE=1 $(AR) rcs $@.tmp $(OBJECTS)
	mv $@.tmp $@

$(SG): $(BUILD)/main.o $(LIB)
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LIBS) -o $@

$(BUILD)/%: tests/%.c $(LIB) tests/check.h
	$(CC) $(FLAGS) $(LDFLAGS) $< $(LIB) $(LIBS) -o $@

test: $(SG) $(BUILD)/test $(BUILD)/history
	$(BUILD)/test $(SG)
	$(BUILD)/history $(SG)

replay: $(BUILD)/replay
	$(BUILD)/replay

gpu: $(BUILD)/test
	$(BUILD)/test --opencl

bench: $(BUILD)/bench
	$(BUILD)/bench

check: demo test replay

sanitize:
	$(MAKE) BUILD=$(BUILD)/sanitize CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all" check

proofs:
	@set -e; for f in research/ca_*/*.lean; do "$(LEAN)" "$$f"; done

# This source kit can build and verify in a directory without the research
# checkout. Include only the binary observations consumed by the C replays.
KIT = spacio-ghosto-native
FILES = Makefile LICENSE RUNTIME.md USAGE.md lean-toolchain include/sg.h \
        $(wildcard src/*.c src/*.h tests/*.c tests/*.h research/ca_*/*.lean journal/native_*.md) \
        research/aie_file_input/devonn.c \
        research/ca_work/moto/stdout.txt research/ca_work/crossover/stdout.txt \
        research/ca_routing/physical/gpu.xz research/ca_routing/physical/gpu-confirm.xz \
        research/ca_routing/physical/parity/gpu.xz \
        $(wildcard research/ca_routing/paired/*.xz)

$(BUILD)/$(KIT)/%: %
	@mkdir -p "$(@D)"
	@cp "$<" "$@"

dist: $(addprefix $(BUILD)/$(KIT)/,$(FILES))
	COPYFILE_DISABLE=1 tar -czf $(BUILD)/$(KIT).tar.gz -C $(BUILD) $(addprefix $(KIT)/,$(FILES))

clean:
	rm -rf build
