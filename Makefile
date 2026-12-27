GAS=$(shell which tms9900-as)
LD=$(shell which tms9900-ld)
CC=$(shell which tms9900-gcc)
OBJCOPY=$(shell which tms9900-objcopy)
OBJDUMP=$(shell which tms9900-objdump)
XGA99?=$(shell which xga99.py)
XDM99?=$(shell which xdm99.py)

FNAME=FCMD

VER:=$(shell grep "\#define APP_VER" src/main.h | cut -d '"' -f2)
FC_MAGIC:=$(shell grep "\#define FC_EXE_MAGIC" src/main.h | cut -d ' ' -f3)
FCSDK_ZIP=fcsdk_$(VER).zip

DOCS_DIR=docs
DOCS_BUILD=build/docs
DOCS_VENV=$(DOCS_BUILD)/venv
DOCS_HTML=$(DOCS_BUILD)/html
DOCS_STAMP=$(DOCS_VENV)/.requirements-installed
SPHINX_BUILD=$(DOCS_VENV)/bin/sphinx-build
DOCS_SOURCES=$(wildcard $(DOCS_DIR)/*.md) $(wildcard $(DOCS_DIR)/api/*.md) $(wildcard $(DOCS_DIR)/_static/*) $(DOCS_DIR)/conf.py

SUPPORT=FC/BOOT FC/LOAD FC/FCMD FC/FCMDXB FC/BIN/DISKIMAGE FC/BIN/FCARC FC/BIN/FCUNARC FC/BIN/FCMENU FC/BIN/FTP FC/BIN/SAMPLE FC/BIN/SAY FC/BIN/TELNET FC/BIN/VIRGIL99 FC/BIN/FONT FC/BIN/MDOSANSI FC/BIN/MDOSFONT FC/BIN/MSXFONT FC/BIN/FCMDANSI FC/BIN/CHARSET

SUBDIRS=hello samshello say tuidemo graphicsdemo apitest sysinfo strtest strfmt listtest vartest exectest termtest termread vdptool gramdump audio sndtest exittest samstest dsrtest dsrcat lvl2file lvl2dir lvl2sector mousetest tipitest socktest tlstest speechtest gfxmodes gfxbitmap gfxpixels gfxlines gfxcircle gfxpaint gfxpages gfxtiles gfxpal gfxattr tuidraw tuiwin tuiwidgets tuievents tuidialogs

# Shipping utilities live apart from the example/test programs.
UTIL_SUBDIRS=charset diskimage fcarc fcmenu ftp telnet virgil font

# I0-I37 API test programs (plus the gfxbitmap transition probe), collected on
# APITEST.DSK. The test programs are validated but are not part of the release.
APITEST_DIRS=apitest sysinfo strtest strfmt listtest vartest exectest termtest termread vdptool audio sndtest exittest samstest dsrtest dsrcat lvl2file lvl2dir lvl2sector mousetest tipitest socktest tlstest speechtest gfxmodes gfxbitmap gfxpixels gfxlines gfxcircle gfxpaint gfxpages gfxtiles gfxpal gfxattr tuidraw tuiwin tuiwidgets tuievents tuidialogs

CFLAGS=\
  -std=gnu99 -nostdlib -ffreestanding -Os -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast -Werror --save-temps -I$(abspath src) -I$(abspath src/libti99)

ASFLAGS=\
  --defsym BASE_ADDR=$(BASE_ADDR) --defsym CONSOLE_ROM=$(CONSOLE_ROM)

ifeq ($(ONE_TARGET),)

# ======================================================================
# TOP-LEVEL DISPATCH (ONE_TARGET not set)
# ======================================================================

.PHONY: all build_0x6000 build_0x0000 subdirs support clean apitest-dsk test-fcarc docs docs-venv docs-requirements api-docs api-docs-check render-docs

all: linkfile.m4 forcecmd_$(VER).zip $(FCSDK_ZIP)

build_0x6000: linkfile.m4
	$(MAKE) ONE_TARGET=1 BASE_ADDR=0x6000

build_0x0000: linkfile.m4
	$(MAKE) ONE_TARGET=1 BASE_ADDR=0x0000

linkfile.m4: scripts/gen-linkfile-m4.py linkfile.m4.in $(wildcard src/*.c) $(wildcard src/*.asm) $(wildcard src/libti99/*.c)
	python3 ./scripts/gen-linkfile-m4.py $@

subdirs: build_0x6000
	cp build_0x6000/fcsdk.linkfile fcsdk/fc.ld
	set -e; for d in $(SUBDIRS); do $(MAKE) -C example/gcc/$$d; done
	set -e; for d in $(UTIL_SUBDIRS); do $(MAKE) -C utilities/gcc/$$d; done

support:
	$(MAKE) -C FC

# Collect the API test programs (the I-series FIADs) on a separate disk.
APITEST.DSK: subdirs
	rm -f $@
	files=""; \
	for d in $(APITEST_DIRS); do \
	  f=$$(sed -n 's/^FNAME=//p' example/gcc/$$d/Makefile); \
	  files="$$files example/gcc/$$d/$$f"; \
	done; \
	python3 $(XDM99) $@ -X 1440 -t -a $$files

apitest-dsk: APITEST.DSK

test-fcarc:
	python3 scripts/test_fcarc.py

$(DOCS_VENV)/bin/python:
	python3 -m venv $(DOCS_VENV)

$(DOCS_STAMP): $(DOCS_VENV)/bin/python $(DOCS_DIR)/requirements.txt
	$(DOCS_VENV)/bin/python -m pip install -r $(DOCS_DIR)/requirements.txt
	touch $@

docs-venv: $(DOCS_VENV)/bin/python

docs-requirements: $(DOCS_STAMP)

docs: render-docs

api-docs:
	python3 scripts/makedocs.py

api-docs-check:
	python3 scripts/makedocs.py --check

render-docs: $(DOCS_STAMP) $(DOCS_SOURCES) api-docs
	$(SPHINX_BUILD) -b html $(DOCS_DIR) $(DOCS_HTML)

forcecmd_$(VER).zip: build_0x6000 build_0x0000 subdirs support
	rm -f $@
	zip -j $@ README.md build_0x0000/FCMD_0000.bin build_0x0000/FCMDG1.bin build_0x6000/FCMD3.RPK build_0x6000/FCMD3C.bin build_0x6000/FCMD3G.bin
	zip -r $@ $(SUPPORT)
	rm -rf build_zip
	mkdir -p build_zip/fcarc
	cp scripts/fcarc.py utilities/gcc/fcarc/README.md build_zip/fcarc/
	cd build_zip && zip -r ../$@ fcarc
	rm -rf build_zip

# Standalone SDK archive. The ROM build regenerates fc_api.h and fcsdk.linkfile;
# copy the linker script into the SDK before packaging.
$(FCSDK_ZIP): build_0x6000
	cp build_0x6000/fcsdk.linkfile fcsdk/fc.ld
	rm -f $@
	zip -r $@ fcsdk

clean:
	rm -f forcecmd_*.zip $(FCSDK_ZIP)
	rm -f api.asm api.banks
	rm -f *.RPK
	rm -f APITEST.DSK
	rm -f linkfile.m4 linkfile fcsdk.linkfile
	rm -fr build_0x6000 build_0x0000 build_zip $(DOCS_BUILD)
	$(MAKE) -C FC clean
	for d in $(SUBDIRS); do $(MAKE) -C example/gcc/$$d clean; done
	for d in $(UTIL_SUBDIRS); do $(MAKE) -C utilities/gcc/$$d clean; done

else

# ======================================================================
# SINGLE-TARGET BUILD (ONE_TARGET=1)
# ======================================================================

BUILD_DIR = build_$(BASE_ADDR)
OBJ_DIR   = $(BUILD_DIR)/objects

BASE_HEX_STR := $(shell printf "%04X" $$(( $(BASE_ADDR) )) )
BASE_80_HEX_STR := $(shell printf "%X" $$(( $(BASE_ADDR) + 0x80 )) )

ifneq ($(filter 0x0000,$(BASE_ADDR)),)
override CONSOLE_ROM=1
endif
CONSOLE_ROM ?= 0

ifeq ($(CONSOLE_ROM),1)
HEADER_SRC = src/header_console.asm
FINAL_BIN  = $(BUILD_DIR)/$(FNAME)_$(BASE_HEX_STR).bin
else
HEADER_SRC = src/header_cart.asm
# Cartridge image stem. The 3 keeps ForceCommand 3 images from colliding with
# ForceCommand 2 (FCMDC/FCMDG) on the same SD card or multi-cart.
CARTNAME   = FCMD3
FINAL_BIN  = $(BUILD_DIR)/$(CARTNAME)C.bin
endif

# Default target when recursing: build the final binary, fcsdk.linkfile, and RPK
.PHONY: _one_target_all
_one_target_all: $(FINAL_BIN) $(BUILD_DIR)/fcsdk.linkfile

# Cartridge-only: also build the RPK (which pulls in FCMD3G.bin)
ifneq ($(CONSOLE_ROM),1)
_one_target_all: $(BUILD_DIR)/$(CARTNAME).RPK
endif

# Console ROM replacement: also build the patched GROM 1
ifeq ($(CONSOLE_ROM),1)
_one_target_all: $(BUILD_DIR)/$(FNAME)G1.bin
endif

CFLAGS += -DCONSOLE_ROM=$(CONSOLE_ROM) -DBASE_ADDR=$(BASE_ADDR) -DBASE_HEX_STR=$(BASE_HEX_STR) -DBASE_80_HEX_STR=$(BASE_80_HEX_STR)

BANKBINS:=$(shell seq -s ' ' -f "$(BUILD_DIR)/bank%1g.page" 0 31)

LDFLAGS=\
  --script=$(BUILD_DIR)/linkfile

HEADBIN:=$(OBJ_DIR)/header.bin

SRCS:=$(sort $(wildcard src/*.c) $(wildcard src/*.asm))
LIBTI99_SRCS=$(sort $(wildcard src/libti99/*.c))

LIBTI99_OBJS:=$(notdir $(LIBTI99_SRCS:.c=.o))
OBJECT_LIST:=$(notdir $(SRCS:.c=.o)) $(LIBTI99_OBJS)
OBJECT_LIST:=$(filter-out api.o header_cart.o header_console.o trampoline.o trampoline_alt.o,$(OBJECT_LIST:.asm=.o)) api.o
OBJECT_LIST+=header.o trampoline.o

LINK_OBJECTS:=$(addprefix $(OBJ_DIR)/,$(OBJECT_LIST))

COMMON_SIZE = 128

# Explicit header rule
$(OBJ_DIR)/header.o: $(HEADER_SRC) | $(OBJ_DIR)
	cd $(OBJ_DIR); $(GAS) $(ASFLAGS) $(abspath $(HEADER_SRC)) -o header.o

# Select trampoline source based on bank switching hardware
ifeq ($(CONSOLE_ROM),1)
TRAMPOLINE_SRC = src/trampoline_alt.asm
else
TRAMPOLINE_SRC = src/trampoline.asm
endif

$(OBJ_DIR)/trampoline.o: $(TRAMPOLINE_SRC) | $(OBJ_DIR)
	cd $(OBJ_DIR); $(GAS) $(ASFLAGS) $(abspath $<) -o trampoline.o

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)
	mkdir -p $(BUILD_DIR)

$(HEADBIN): $(BUILD_DIR)/$(FNAME).elf
	$(OBJCOPY) -O binary -j .text $< $(HEADBIN)
	@dd if=/dev/null of=$(HEADBIN) bs=$(COMMON_SIZE) seek=1

# Bank 0 also carries the initialised .data image. The linker only checks
# .bank0 against the 8K region, so verify the combined page here; otherwise
# .data is silently truncated (and the console ROM build crashes at startup).
$(BUILD_DIR)/bank0.page: $(BUILD_DIR)/$(FNAME).elf $(HEADBIN)
	$(OBJCOPY) -O binary -j .data $< $(OBJ_DIR)/data.bin_tmp
	$(OBJCOPY) -O binary -j .bank0 $< $(OBJ_DIR)/$(@F)_tmp
	cat $(HEADBIN) $(OBJ_DIR)/$(@F)_tmp $(OBJ_DIR)/data.bin_tmp >$@
	@sz=$$(wc -c <$@); if [ $$sz -gt 8192 ]; then \
		echo "error: bank0 page overflow ($$sz bytes, max 8192)" >&2; \
		rm -f $@; exit 1; \
	fi
	@dd if=/dev/null of=$@ bs=8192 seek=1

$(BUILD_DIR)/bank%.page: $(BUILD_DIR)/$(FNAME).elf $(HEADBIN)
	$(OBJCOPY) -O binary -j .$(basename $(@F)) $< $(OBJ_DIR)/$(@F)_tmp
	cat $(HEADBIN) $(OBJ_DIR)/$(@F)_tmp >$@
	@dd if=/dev/null of=$@ bs=8192 seek=1

# Console ROM: 512KB image with original console ROM patched in
ifeq ($(CONSOLE_ROM),1)
$(FINAL_BIN): $(BANKBINS) 994a_rom/994a_rom_8k.bin
	cat $(BANKBINS) > $@
	dd if=/dev/zero bs=1 count=$$((512*1024 - 256*1024 - 8192)) >> $@ 2>/dev/null
	cat 994a_rom/994a_rom_8k.bin >> $@

# Assembled GPL power-up routine for the patched GROM 1
$(BUILD_DIR)/powerup.grom: src/gpl-powerup.g99 $(BUILD_DIR)/$(FNAME).elf
	python3 $(XGA99) -D "_START=>$$(grep ' _start$$' $(BUILD_DIR)/mapfile | sed 's/.*0x0*//' | sed 's/ .*//')" -o $@ $<

# Patched GROM 1 with powerup routine branching to _start
$(BUILD_DIR)/$(FNAME)G1.bin: 994a_rom/994a_grom1.bin $(BUILD_DIR)/powerup.grom
	python3 scripts/patch_grom1.py \
		--input 994a_rom/994a_grom1.bin \
		--boot $(BUILD_DIR)/powerup.grom \
		--output $@
else
$(FINAL_BIN): $(BANKBINS)
	cat $^ >$@
endif

# GROM boot binary — cartridge only
ifneq ($(CONSOLE_ROM),1)
$(BUILD_DIR)/$(CARTNAME)G.bin: src/gpl-boot.g99 $(BUILD_DIR)/$(FNAME).elf
	python3 $(XGA99) -D "CART=$(shell echo -n '>' ; grep _cart $(BUILD_DIR)/mapfile | sed 's/^\s*0x0*\([0-9a-f]*\) *_cart/\1/')" -o $@ $<
endif

$(BUILD_DIR)/$(FNAME).elf: $(LINK_OBJECTS) $(BUILD_DIR)/linkfile
	$(LD) $(LINK_OBJECTS) $(LDFLAGS) -o $(BUILD_DIR)/$(FNAME).elf -Map=$(BUILD_DIR)/mapfile

$(BUILD_DIR)/linkfile: linkfile.m4 | $(BUILD_DIR)
	m4 -DBASE_ADDR=$(BASE_ADDR) -DOBJDIR=$(OBJ_DIR) $< > $@

# Compilation rules
HDRS := $(wildcard src/*.h src/libti99/*.h)

$(OBJ_DIR)/%.o: src/%.c $(HDRS) | $(OBJ_DIR)
	cd $(OBJ_DIR); $(CC) -c $(abspath $<) $(CFLAGS) -o $(notdir $@)

$(OBJ_DIR)/%.o: src/%.asm | $(OBJ_DIR)
	cd $(OBJ_DIR); $(GAS) $(ASFLAGS) $(abspath $<) -o $(notdir $@)

$(OBJ_DIR)/%.o: src/libti99/%.c $(HDRS) | $(OBJ_DIR)
	cd $(OBJ_DIR); $(CC) -c $(abspath $<) $(CFLAGS) -o $(notdir $@)

# API table generation (per-variant — bank addresses depend on BASE_ADDR)
$(OBJ_DIR)/api.asm: fc_api.lst scripts/makeapi.py fc_api_template $(HDRS) | $(OBJ_DIR)
	grep DECLARE_BANKED src/libti99/*.h src/*.h >$(OBJ_DIR)/api.banks
	python3 ./scripts/makeapi.py fc_api.lst $(OBJ_DIR)/api.asm $(OBJ_DIR)/api.banks fcsdk/fc_api.h $(BASE_ADDR)

# api.asm is per-variant (in OBJ_DIR), so explicit rule needed — pattern rule looks for it at project root
$(OBJ_DIR)/api.o: $(OBJ_DIR)/api.asm | $(OBJ_DIR)
	cd $(OBJ_DIR); $(GAS) $(ASFLAGS) $(abspath $<) -o api.o

# fcsdk linkfile — symbols for client programs
$(BUILD_DIR)/fcsdk.linkfile: $(BUILD_DIR)/$(FNAME).elf src/main.h
	( echo "fc_magic = $(FC_MAGIC);" ) > $@
	( echo -n "memcpy = 0x"; grep gcc_memcpy $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_memcpy/\1;/' ) >> $@
	( echo -n "memset = 0x"; grep gcc_memset $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_memset/\1;/' ) >> $@
	( echo -n "__adddf3 = 0x"; grep gcc_adddf3 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_adddf3/\1;/' ) >> $@
	( echo -n "__subdf3 = 0x"; grep gcc_subdf3 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_subdf3/\1;/' ) >> $@
	( echo -n "__muldf3 = 0x"; grep gcc_muldf3 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_muldf3/\1;/' ) >> $@
	( echo -n "__divdf3 = 0x"; grep gcc_divdf3 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_divdf3/\1;/' ) >> $@
	( echo -n "__ltdf2 = 0x"; grep gcc_d_compare $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_d_compare/\1;/' ) >> $@
	( echo -n "__ledf2 = 0x"; grep gcc_d_compare $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_d_compare/\1;/' ) >> $@
	( echo -n "__gtdf2 = 0x"; grep gcc_d_compare $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_d_compare/\1;/' ) >> $@
	( echo -n "__gedf2 = 0x"; grep gcc_d_compare $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_d_compare/\1;/' ) >> $@
	( echo -n "__eqdf2 = 0x"; grep gcc_eqdf2 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_eqdf2/\1;/' ) >> $@
	( echo -n "__nedf2 = 0x"; grep gcc_eqdf2 $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_eqdf2/\1;/' ) >> $@
	( echo -n "__floatsidf = 0x"; grep gcc_floatsidf $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_floatsidf/\1;/' ) >> $@
	( echo -n "__fixdfsi = 0x"; grep gcc_fixdfsi $(BUILD_DIR)/mapfile | egrep -v '\.' | sed 's/^\s*0x0*\([0-9a-f]*\) *gcc_fixdfsi/\1;/' ) >> $@

# Cartridge-only: RPK packaging
ifneq ($(CONSOLE_ROM),1)
$(BUILD_DIR)/$(CARTNAME).RPK: $(FINAL_BIN) $(BUILD_DIR)/$(CARTNAME)G.bin layout.xml
	cp layout.xml $(BUILD_DIR)/
	cd $(BUILD_DIR) && zip $(CARTNAME).RPK $(CARTNAME)C.bin $(CARTNAME)G.bin layout.xml

$(BUILD_DIR)/$(CARTNAME)_ALT.RPK: $(FINAL_BIN) layout_alt.xml
	cp $(FINAL_BIN) layout_alt.xml /tmp
	mv /tmp/layout_alt.xml /tmp/layout.xml
	cd /tmp && zip $@ layout.xml $(CARTNAME)C.bin
	mv /tmp/$@ $(BUILD_DIR)/
endif

endif
