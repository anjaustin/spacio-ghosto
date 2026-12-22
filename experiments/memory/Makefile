# Memory layer experiment. It is not part of make check or the kit.
# LCVDB comes from Moltar: make LCVDB=/path/to/moltar/research/lcvdb
ROOT = ../..
CC ?= cc
OUT = $(ROOT)/build/memory
LCVDB_SOURCES = init_ref.c build_ref.c search_ref.c distance_ref.c

$(OUT)/memory: memory.c $(ROOT)/build/libsg.a | $(OUT)
	@test -n "$(LCVDB)" || { echo 'Set LCVDB to the research/lcvdb directory of Moltar de9669b37.' >&2; exit 2; }
	$(CC) -std=c11 -O2 -Wall -Wextra -Werror -I$(ROOT)/include -I$(LCVDB) -o $@ memory.c \
	  $(addprefix $(LCVDB)/,$(LCVDB_SOURCES)) $(ROOT)/build/libsg.a -ldl -lpthread

$(ROOT)/build/libsg.a:
	$(MAKE) -C $(ROOT) build/libsg.a

$(OUT):
	mkdir -p $@
