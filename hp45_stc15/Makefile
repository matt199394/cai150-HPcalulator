# HP-45 emulator for CAI-150 (STC IAP15W413AS)
SDCC ?= sdcc
STCCODESIZE ?= 13312
ROM_HEADER = hp45_rom.h
SDCCOPTS ?= -mmcs51 --code-size $(STCCODESIZE) --xram-size 256 --idata-loc 0x70 --opt-code-size

OBJ = build/hp45_core.rel build/stc15_hw.rel build/main.rel

all: hp45_stc15.hex

build:
	mkdir -p build

build/%.rel: %.c hp45_core.h stc15_hw.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp45 --obj /path/to/cal45.obj"; \
	    exit 1; \
	}
	$(SDCC) $(SDCCOPTS) -o $@ -c $<

hp45_stc15.hex: $(OBJ)
	$(SDCC) $(SDCCOPTS) -o hp45_stc15.ihx $(OBJ)
	@cat hp45_stc15.mem | grep -E "ROM/EPROM|EXTERNAL RAM|Stack starts"
	cp hp45_stc15.ihx hp45_stc15.hex

host-test: host_test.c hp45_core.c hp45_core.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp45 --obj /path/to/cal45.obj"; \
	    exit 1; \
	}
	gcc -O2 -Wall -Wextra -o build/host_test host_test.c hp45_core.c
	./build/host_test

clean:
	rm -rf build hp45_stc15.hex hp45_stc15.ihx hp45_stc15.mem hp45_stc15.map hp45_stc15.lk

.PHONY: all clean host-test
