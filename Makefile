#PROJ_NAME?=$(shell pwd | sed 's-[a-zA-Z/]*/--g')
PROJ_NAME?=retro_wm
PREFIX?=/usr/local
STDCVER?=c23


ifeq '$(DEBUG)' 'TRUE'
	DEBUG_BUILD_MACRO=-D_RWM_DEBUG_BUILD_
	DEBUG_BUILD_FLAG=-g
endif

CC=gcc
LD=gcc


SRC=./src
BIN=./bin
INC=./include
LUA=./lua

TARGET=$(BIN)/$(PROJ_NAME).elf

OBJS=$(shell find ./src -type f -iname '*.c' | sed 's-\./src-\./bin-g' | sed 's/\.c/\.o/g')
BUILD_SCRIPTS=$(shell find ./scripts -type f)

LIBX11_CFLAGS=$(shell pkg-config --cflags xorg-server x11)
LIBX11_LDFLAGS=$(shell pkg-config --libs xorg-server x11)

LIBLUA_CFLAGS=$(shell pkg-config --cflags lua)
LIBLUA_LDFLAGS=$(shell pkg-config --libs lua)

LIBGLIB2_CFLAGS=$(shell pkg-config --cflags glib-2.0 gio-2.0)
LIBGLIB2_LDFLAGS=$(shell pkg-config --libs glib-2.0 gio-2.0)

LIB_CFLAGS=$(LIBX11_CFLAGS) $(LIBLUA_CFLAGS) $(LIBGLIB2_CFLAGS)
LIB_LDFLAGS=$(LIBX11_LDFLAGS) $(LIBLUA_LDFLAGS) $(LIBGLIB2_LDFLAGS)


MACROS=$(DEBUG_BUILD_MACRO) -DPREFIX='"$(PREFIX)"' -D_DEFAULT_SOURCE -D_BSD_SOURCE -D_XOPEN_SOURCE=700L

CFLAGS_BASE=$(LIB_CFLAGS) -Wall -Wextra -std=$(STDCVER) -DPROJ_NAME=$(PROJ_NAME) $(MACROS) $(DEBUG_BUILD_FLAG)
CFLAGS=-I$(INC) $(CFLAGS_BASE) -Werror
CLANGDFLAGS=-I.$(INC) $(CFLAGS_BASE)
LDFLAGS=$(LIB_LDFLAGS) $(DEBUG_BUILD_FLAG)

test: clean .clangd build
	~/.scripts/test_wm.sh $(TARGET)

install: build
	mkdir -p $(PREFIX)/share/RWM $(PREFIX)/share/RWM/lua $(PREFIX)/share/RWM/lua/meta
	cp -t $(PREFIX)/share/RWM/lua $(LUA)/*.lua
	cp -t $(PREFIX)/share/RWM/lua/meta $(LUA)/meta/*.lua
	sed 's|__RWM_SYSTEM_SHARE__|$(PREFIX)/share/RWM/lua|g' $(LUA)/.luarc.json > $(PREFIX)/share/RWM/.luarc.json
	cp $(TARGET) $(PREFIX)/bin/$(PROJ_NAME)
	chmod 755 $(PREFIX)/bin/$(PROJ_NAME)
	chmod 644 $(PREFIX)/share/RWM/lua/*.lua
	chmod 644 $(PREFIX)/share/RWM/lua/meta/*.lua
	chmod 644 $(PREFIX)/share/RWM/.luarc.json

build: clean dirs .clangd scripts $(TARGET)


scripts: $(BUILD_SCRIPTS)
	@echo "Processing build-time automation scripts..."
	@for script in $^; do \
		chmod +x $$script; \
		echo "Running script, " $$script; \
		$$script; \
	done
		
	

.SILENT:

$(TARGET): $(OBJS)
	$(LD) $^ $(LDFLAGS) -o $@

$(OBJS): $(BIN)/%.o : $(SRC)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	@rm -fv $(BIN)/*.elf
	@rm -fv $(BIN)/*.o

clangd_config: clean_clangd .clangd

clean_clangd:
	@rm -fv .clangd

.clangd:
	echo -e "CompileFlags:\n  Add: [" > $@
	echo '    -xc, $(shell echo ${CLANGDFLAGS} | sed "s- -, -g")' >> $@
	echo -e "  ]\n  Compiler: gcc" >> $@

dirs: $(SRC) $(BIN) $(INC) $(LUA)
	mkdir -p $^


.PHONY: $(BUILD_SCRIPTS)

