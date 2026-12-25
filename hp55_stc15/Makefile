# HP-55 emulator for CAI-150 (STC IAP15W413AS)
SDCC ?= sdcc
STCCODESIZE ?= 13312
ROM_HEADER = hp55_rom.h
SDCCOPTS ?= -mmcs51 --code-size $(STCCODESIZE) --xram-size 256 --idata-loc 0x60 --opt-code-size

OBJ = build/hp55_core.rel build/stc15_hw.rel build/main.rel

all: hp55_stc15.hex

build:
	mkdir -p build

build/%.rel: %.c hp55_core.h stc15_hw.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp55 --obj /path/to/cal55.obj"; \
	    exit 1; \
	}
	$(SDCC) $(SDCCOPTS) -o $@ -c $<

hp55_stc15.hex: $(OBJ)
	$(SDCC) $(SDCCOPTS) -o hp55_stc15.ihx $(OBJ)
	@cat hp55_stc15.mem | grep -E "ROM/EPROM|EXTERNAL RAM|Stack starts|largest spare"
	cp hp55_stc15.ihx hp55_stc15.hex

host-test: host_test.c hp55_core.c hp55_core.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp55 --obj /path/to/cal55.obj"; \
	    exit 1; \
	}
	gcc -O2 -Wall -Wextra -o build/host_test host_test.c hp55_core.c
	./build/host_test

clean:
	rm -rf build hp55_stc15.hex hp55_stc15.ihx hp55_stc15.mem hp55_stc15.map hp55_stc15.lk

.PHONY: all clean host-test
