BUILD ?= build
LEAN ?= lean
PYTHON ?= python3
CFLAGS ?= -O3
# The source is C99. C11 also lets the compiler assume that loops end, which
# measured 2% faster.
FLAGS = -std=c11 -Wall -Wextra -Werror -fvisibility=hidden -Iinclude -Isrc $(CPPFLAGS) $(CFLAGS)
LIBS = -ldl $(LDLIBS)
MODULES = program cpu lanes count compiler reader session storage sha256 history opencl aie learning devonn system
OBJECTS = $(addprefix $(BUILD)/,$(addsuffix .o,$(MODULES)))
LIB = $(BUILD)/libsg.a
PARTS = $(BUILD)/parts.a
OBJCOPY ?= objcopy
SG = $(BUILD)/sg
# What the compiler itself calls. Empty keeps the versions of the C library.
MEMORY = $(BUILD)/memory.o
# Written again only if it differs. Everything compiled depends on it, so a
# change of compiler or flags rebuilds. Some versions of make compare whole
# seconds: wait, or what was built within this one would look newer.
FLAGS_FILE = $(BUILD)/flags
COMMAND := $(CC) $(FLAGS) $(LDFLAGS) $(LIBS) $(MEMORY)

.PHONY: demo all test check replay proofs sanitize bench gpu clean android standalone
.PHONY: standalone-check dist force exports imports header-check evidence proofs-check
.PHONY: temporal temporal-bench wavefront wavefront-bench redteam redteam-bench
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

$(BUILD)/%.o: src/%.c src/internal.h src/system.h include/sg.h Makefile $(FLAGS_FILE) | $(BUILD)
	$(CC) $(FLAGS) -c $< -o $@

$(BUILD)/opencl.o: src/route.cl.h

# Every module with its internals, for sg and the tests.
$(PARTS): $(OBJECTS) Makefile
	$(RM) $@.tmp
	ZERO_AR_DATE=1 $(AR) rcs $@.tmp $(OBJECTS)
	mv $@.tmp $@

# One object that exports only what include/sg.h declares. The linker of
# Darwin makes the hidden symbols local by itself.
$(LIB): $(OBJECTS) Makefile
	$(CC) -r -nostdlib $(OBJECTS) -o $(BUILD)/libsg.o
	$(if $(filter Darwin,$(shell uname -s)),,$(OBJCOPY) --localize-hidden $(BUILD)/libsg.o)
	$(RM) $@.tmp
	ZERO_AR_DATE=1 $(AR) rcs $@.tmp $(BUILD)/libsg.o
	mv $@.tmp $@

# Or the compiler would turn these loops into calls to the functions they are.
$(BUILD)/memory.o $(BUILD)/system.o: FLAGS += -ffreestanding

$(SG): $(BUILD)/main.o $(MEMORY) $(PARTS) $(FLAGS_FILE)
	$(CC) $(FLAGS) $(LDFLAGS) $(filter %.o %.a,$^) $(LIBS) -o $@

# Linux only: one static file that links no library, not even the C library.
# It has every command and executor except OpenCL, whose driver needs one.
# Fortified headers call the C library's checked copies, so they are off.
standalone: | $(BUILD)
	$(CC) $(FLAGS) -DSG_STANDALONE -U_FORTIFY_SOURCE -ffreestanding -fstack-protector-strong -static -nostdlib \
	  $(LDFLAGS) $(addprefix src/,$(addsuffix .c,main $(filter-out devonn,$(MODULES)) memory linux)) \
	  -o $(BUILD)/sg-standalone

standalone-check: standalone $(BUILD)/history $(BUILD)/cli
	$(BUILD)/history $(BUILD)/sg-standalone
	$(BUILD)/cli $(BUILD)/sg-standalone

# Some tests include a module, to reach or replace parts of it.
$(BUILD)/%: tests/%.c $(PARTS) tests/check.h tests/xz.h $(wildcard src/*.c src/*.h) $(FLAGS_FILE)
	$(CC) $(FLAGS) $(LDFLAGS) $< $(PARTS) $(LIBS) -o $@

# This one sees only the public header and library.
$(BUILD)/api: tests/api.c $(LIB) include/sg.h $(FLAGS_FILE)
	$(CC) -std=c11 -Wall -Wextra -Werror -Iinclude $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< $(LIB) $(LIBS) -o $@

# Names that begin with two underscores belong to the compiler: a sanitizer adds some.
exports: $(LIB)
	@nm -g $(LIB) | awk '$$2 ~ /^[TDBSC]$$/ && $$3 !~ /^__/ {sub(/^_/, "", $$3); print $$3}' | sort >$(BUILD)/exported
	@grep -o 'sg_[a-z_]*(' include/sg.h | tr -d '(' | sort -u >$(BUILD)/declared
	@cmp $(BUILD)/exported $(BUILD)/declared
	@echo "libsg.a: exports the $$(wc -l <$(BUILD)/declared | tr -d ' ') functions of sg.h, nothing else"

# RUNTIME.md lists what sg asks the system for. The C library's startup file,
# left out here, asks for more. So does an instrumented build, or one with the
# C library's memory code.
INSTRUMENTED = $(filter -fsanitize% -fprofile% --coverage,$(CFLAGS) $(CPPFLAGS) $(LDFLAGS))
imports: $(SG)
ifeq ($(MEMORY)$(INSTRUMENTED),$(BUILD)/memory.o)
	@$(CC) -r -nostdlib $(BUILD)/main.o $(MEMORY) $(PARTS) -o $(BUILD)/sg.o
	@nm -u $(BUILD)/sg.o | awk '{n = $$NF; sub(/[@$$].*/, "", n)} n !~ /^_/ || n ~ /^_[a-z]/ {sub(/^_/, "", n); print n}' | \
	  sort -u >$(BUILD)/imported
	@awk -F'|' '/^[|] Needed for/ {t = 1} !/^[|]/ {t = 0} t {print $$3}' RUNTIME.md | grep -o '`[a-z_]*`' | \
	  tr -d '`' | sort -u >$(BUILD)/listed
	@diff $(BUILD)/listed $(BUILD)/imported
	@echo "sg: asks the system for the $$(wc -l <$(BUILD)/listed | tr -d ' ') calls listed in RUNTIME.md, nothing else"
else
	@echo "sg: calls not compared with RUNTIME.md in this build"
endif

# Needs a C++ compiler: the header is C++ too, with C linkage.
header-check: $(LIB)
	$(CXX) -std=c++11 -Wall -Wextra -Werror -Iinclude $(LDFLAGS) tests/header.cpp $(LIB) $(LIBS) -o $(BUILD)/header
	$(BUILD)/header

test: $(SG) exports imports $(BUILD)/api $(BUILD)/system $(BUILD)/test $(BUILD)/refuse $(BUILD)/fail \
      $(BUILD)/inside $(BUILD)/lanes $(BUILD)/count $(BUILD)/history $(BUILD)/crash $(BUILD)/cli
	$(BUILD)/api
	$(BUILD)/system
	$(BUILD)/test $(SG)
	$(BUILD)/refuse
	$(BUILD)/fail $(BUILD)/test
	$(BUILD)/inside
	$(BUILD)/lanes
	$(BUILD)/count
	$(BUILD)/history $(SG)
	$(BUILD)/crash
	$(BUILD)/cli $(SG)

replay: $(BUILD)/replay
	$(BUILD)/replay

gpu: $(BUILD)/test
	$(BUILD)/test --opencl

bench: $(BUILD)/bench
	$(BUILD)/bench

# The tests come first, also with -j: the demo stands on what they check.
check: test
	@$(MAKE) --no-print-directory demo replay

sanitize:
	$(MAKE) BUILD=$(BUILD)/sanitize CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all" MEMORY= check

proofs:
	@set -e; for f in $(wildcard research/ca_*/*.lean experiments/native/Proof*.lean); do "$(LEAN)" "$$f"; done

# Theorem names and axioms, and changed proofs that Lean must refuse.
proofs-check:
	@set -e; for d in work redteam applications; do \
	  PYTHONDONTWRITEBYTECODE=1 "$(PYTHON)" research/ca_$$d/check_lean.py --lean "$(LEAN)"; done

$(BUILD)/net: experiments/native/net.c $(LIB) include/sg.h $(FLAGS_FILE)
	$(CC) -std=c11 -Iinclude $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $< $(LIB) $(LIBS) -lpthread -o $@

# Packed-time experiment (full checkout). The reference uses the library's
# ordinary program builders, audit and scalar scatterer.
$(BUILD)/temporal_%: experiments/native/temporal_%.c experiments/native/temporal.c \
                     experiments/native/temporal.h tests/check.h $(PARTS) $(FLAGS_FILE)
	$(CC) $(FLAGS) -Itests $(LDFLAGS) $< experiments/native/temporal.c $(PARTS) $(LIBS) -o $@

temporal: $(BUILD)/temporal_test $(BUILD)/temporal_bench
	$(BUILD)/temporal_test
	$(BUILD)/temporal_bench check

temporal-bench: $(BUILD)/temporal_bench
	$(BUILD)/temporal_bench bench

WAVEFRONT = experiments/native/wavefront.c experiments/native/temporal.c \
            experiments/native/wavefront.h experiments/native/temporal.h \
            tests/check.h $(PARTS) $(FLAGS_FILE)

$(BUILD)/wavefront: experiments/native/wavefront_test.c experiments/native/wavefront_control.h $(WAVEFRONT)
	$(CC) $(FLAGS) -Itests $(LDFLAGS) $(filter %.c %.a,$^) $(LIBS) -o $@

wavefront: $(BUILD)/wavefront
	$(BUILD)/wavefront check

wavefront-bench: $(BUILD)/wavefront
	$(BUILD)/wavefront bench

$(BUILD)/redteam: experiments/native/redteam.c $(WAVEFRONT)
	$(CC) $(FLAGS) -Itests $(LDFLAGS) $(filter %.c %.a,$^) $(LIBS) -o $@

redteam: $(BUILD)/redteam
	$(BUILD)/redteam
	$(PYTHON) -B -S experiments/native/redteam.py

# Little-endian ARM64 benchmark; kept out of pass/fail evidence.
$(BUILD)/redteam_bench: experiments/native/redteam_bench.c experiments/native/wavefront.c \
                         experiments/native/wavefront.h experiments/native/wavefront_control.h \
                         tests/check.h $(PARTS) $(FLAGS_FILE)
	$(CC) $(FLAGS) -Itests $(LDFLAGS) $(filter %.c %.a,$^) $(LIBS) -o $@

redteam-bench: $(BUILD)/redteam_bench
	$(BUILD)/redteam_bench

# The net tool against its witness, and the checks of the published research.
# Python 3 and nothing else. Leaves no files in the pinned directories.
evidence: export PYTHONDONTWRITEBYTECODE = 1
evidence: $(BUILD)/net temporal wavefront redteam
	$(PYTHON) experiments/native/witness_test.py
	$(PYTHON) experiments/native/check.py $(BUILD)/net
	@set -e; for d in ca_applications ca_redteam ca_routing ca_work aie_file_input; do \
	  echo "research/$$d"; $(PYTHON) -S -m unittest discover -s research/$$d; done
	$(PYTHON) -S research/ca_work/verify.py
	$(PYTHON) -S research/ca_redteam/verify_redteam.py

# This source kit can build and verify in a directory without the research
# checkout. Include only the binary observations consumed by the C replays.
KIT = spacio-ghosto-native
FILES = Makefile LICENSE RUNTIME.md USAGE.md lean-toolchain include/sg.h \
        $(wildcard src/*.c src/*.h tests/*.c tests/*.h tests/*.cpp research/ca_*/*.lean journal/native_*.md) \
        .github/workflows/check.yml research/aie_file_input/devonn.c \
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
