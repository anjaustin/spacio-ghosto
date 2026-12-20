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
# Written again only if it differs. Everything compiled depends on it, so a
# change of compiler or flags rebuilds. Some versions of make compare whole
# seconds: wait, or what was built within this one would look newer.
FLAGS_FILE = $(BUILD)/flags
COMMAND := $(CC) $(FLAGS) $(LDFLAGS) $(LIBS) $(MEMORY)

.PHONY: demo all test check replay proofs sanitize bench gpu clean android standalone
.PHONY: standalone-check dist force
demo: $(SG)
	$(SG) demo

all: $(SG) $(LIB)

# Cross-compile only. Neither install nor run anything on a device.
ANDROID_CC ?= aarch64-linux-android34-clang
android: | $(BUILD)
	$(ANDROID_CC) $(FLAGS) $(addprefix src/,$(addsuffix .c,main $(MODULES))) -ldl -o $(BUILD)/sg-android
	$(ANDROID_CC) -std=gnu11 -O2 -Wall -Wextra -Werror research/aie_file_input/devonn.c -ldl -o $(BUILD)/devonn

# The mark lets `make clean` tell this directory from one it did not create.
$(BUILD):
	mkdir -p "$@"
	@touch "$@/made-by-make"

$(FLAGS_FILE): force | $(BUILD)
	@echo '$(subst ','\'',$(COMMAND))' | cmp -s - $@ || { \
	  ! ls $(BUILD)/*.o >/dev/null 2>&1 || sleep 1; \
	  echo '$(subst ','\'',$(COMMAND))' >$@; }

$(BUILD)/%.o: src/%.c src/internal.h include/sg.h Makefile $(FLAGS_FILE) | $(BUILD)
	$(CC) $(FLAGS) -c $< -o $@

$(BUILD)/opencl.o: src/route.cl.h

$(LIB): $(OBJECTS) Makefile
	$(RM) $@.tmp
	ZERO_AR_DATE=1 $(AR) rcs $@.tmp $(OBJECTS)
	mv $@.tmp $@

# Or the compiler would turn these loops into calls to the functions they are.
$(BUILD)/memory.o $(BUILD)/system.o: FLAGS += -ffreestanding

$(SG): $(BUILD)/main.o $(MEMORY) $(LIB) $(FLAGS_FILE)
	$(CC) $(FLAGS) $(LDFLAGS) $(filter %.o %.a,$^) $(LIBS) -o $@

# Linux only: one static file that links no library, not even the C library.
# It has every command and executor except OpenCL, whose driver needs one.
standalone: | $(BUILD)
	$(CC) $(FLAGS) -DSG_STANDALONE -ffreestanding -fstack-protector-strong -static -nostdlib \
	  $(LDFLAGS) $(addprefix src/,$(addsuffix .c,main $(filter-out devonn,$(MODULES)) memory linux)) \
	  -o $(BUILD)/sg-standalone

standalone-check: standalone $(BUILD)/history $(BUILD)/cli
	$(BUILD)/history $(BUILD)/sg-standalone
	$(BUILD)/cli $(BUILD)/sg-standalone

# Some tests include a module, to reach or replace parts of it.
$(BUILD)/%: tests/%.c $(LIB) tests/check.h tests/xz.h $(wildcard src/*.c) $(FLAGS_FILE)
	$(CC) $(FLAGS) $(LDFLAGS) $< $(LIB) $(LIBS) -o $@

test: $(SG) $(BUILD)/system $(BUILD)/test $(BUILD)/refuse $(BUILD)/history $(BUILD)/crash $(BUILD)/cli
	$(BUILD)/system
	$(BUILD)/test $(SG)
	$(BUILD)/refuse
	$(BUILD)/history $(SG)
	$(BUILD)/crash
	$(BUILD)/cli $(SG)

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
	@[ ! -e "$(BUILD)" ] || [ "$(BUILD)" = build ] || [ -f "$(BUILD)/made-by-make" ] || \
	  { echo "$(BUILD) was not created by make. Nothing was removed." >&2; exit 1; }
	rm -rf "$(BUILD)"
