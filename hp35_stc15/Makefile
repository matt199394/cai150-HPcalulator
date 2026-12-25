# HP-35 emulator for CAI-150 (STC IAP15W413AS)
SDCC ?= sdcc
STCCODESIZE ?= 13312
ROM_HEADER = hp35_rom.h
SDCCOPTS ?= -mmcs51 --code-size $(STCCODESIZE) --xram-size 256 --idata-loc 0x70 --opt-code-size

OBJ = build/hp35_core.rel build/stc15_hw.rel build/main.rel

all: hp35_stc15.hex

build:
	mkdir -p build

build/%.rel: %.c hp35_core.h stc15_hw.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp35 --pde /path/to/hp35_lcd.pde"; \
	    exit 1; \
	}
	$(SDCC) $(SDCCOPTS) -o $@ -c $<

hp35_stc15.hex: $(OBJ)
	$(SDCC) $(SDCCOPTS) -o hp35_stc15.ihx $(OBJ)
	@cat hp35_stc15.mem | grep -E "ROM/EPROM|EXTERNAL RAM|Stack starts"
	cp hp35_stc15.ihx hp35_stc15.hex

host-test: host_test.c hp35_core.c hp35_core.h | build
	@test -f $(ROM_HEADER) || { \
	    echo "ERROR: missing $(ROM_HEADER): HP ROM is not included for copyright reasons."; \
	    echo "Generate the header with: python3 ../tools/gen_rom_headers.py hp35 --pde /path/to/hp35_lcd.pde"; \
	    exit 1; \
	}
	gcc -O2 -Wall -Wextra -o build/host_test host_test.c hp35_core.c
	./build/host_test

clean:
	rm -rf build hp35_stc15.hex hp35_stc15.ihx hp35_stc15.mem hp35_stc15.map hp35_stc15.rst hp35_stc15.sym

.PHONY: all clean host-test
