BUILD ?= build
LEAN ?= lean
CFLAGS ?= -O3
# The source is C99. C11 also lets the compiler assume that loops end, which
# measured 2% faster.
FLAGS = -std=c11 -Wall -Wextra -Werror -Iinclude -Isrc $(CPPFLAGS) $(CFLAGS)
LIBS = -ldl $(LDLIBS)
MODULES = program cpu compiler reader session storage sha256 history opencl aie learning devonn system
OBJECTS = $(addprefix $(BUILD)/,$(addsuffix .o,$(MODULES)))
LIB = $(BUILD)/libsg.a
SG = $(BUILD)/sg
# What the compiler itself calls. Empty keeps the versions of the C library.
MEMORY = $(BUILD)/memory.o

.PHONY: demo all test check replay proofs sanitize bench gpu clean android standalone dist
demo: $(SG)
	$(SG) demo

all: $(SG) $(LIB)

# Cross-compile only. Neither install nor run anything on a device.
ANDROID_CC ?= aarch64-linux-android34-clang
android: | $(BUILD)
	$(ANDROID_CC) $(FLAGS) $(addprefix src/,$(addsuffix .c,main $(MODULES))) -ldl -o $(BUILD)/sg-android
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

# Or the compiler would turn these loops into calls to the functions they are.
$(BUILD)/memory.o $(BUILD)/system.o: FLAGS += -ffreestanding

$(SG): $(BUILD)/main.o $(MEMORY) $(LIB)
	$(CC) $(FLAGS) $(LDFLAGS) $^ $(LIBS) -o $@

# Linux only: one static file that links no library, not even the C library.
# It has every command and executor except OpenCL, whose driver needs one.
standalone: | $(BUILD)
	$(CC) $(FLAGS) -DSG_STANDALONE -ffreestanding -fstack-protector-strong -static -nostdlib \
	  $(LDFLAGS) $(addprefix src/,$(addsuffix .c,main $(filter-out devonn,$(MODULES)) memory linux)) \
	  -o $(BUILD)/sg-standalone

$(BUILD)/%: tests/%.c $(LIB) tests/check.h tests/xz.h src/memory.c src/sha256.c
	$(CC) $(FLAGS) $(LDFLAGS) $< $(LIB) $(LIBS) -o $@

test: $(SG) $(BUILD)/system $(BUILD)/test $(BUILD)/history
	$(BUILD)/system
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
	$(MAKE) BUILD=$(BUILD)/sanitize CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all" MEMORY= check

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
