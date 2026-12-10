CC     ?= gcc
CFLAGS ?= -O2 -static -Wall
NAMES  := loop scan_hot random skewed chase window matmul stencil
OUT    ?= ../build/bench

all: $(addprefix $(OUT)/,$(NAMES))

$(OUT)/%: bench.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -DBENCH_$* $< -o $@
