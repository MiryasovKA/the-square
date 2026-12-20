# The Square — семестровый проект (РТУ МИРЭА)
# Сборка: make program | make test | make web
# Windows: MinGW + SDL3 + Lua в E:\rkps, emsdk в D:\emsdk
# Linux:   SDL3 и Lua 5.5 установлены в /usr/local (см. Dockerfile)

ifeq ($(OS),Windows_NT)
CC      = E:\rkps\mingw64\bin\gcc.exe
SDLINC  = E:\rkps\SDL3-3.4.22\x86_64-w64-mingw32\include
SDLLIB  = E:\rkps\SDL3-3.4.22\x86_64-w64-mingw32\lib
LUO     = E:\rkps\lua-5.5.1\src
EXE     = .exe
SYSLIBS =
EMCC    = D:\emsdk\upstream\emscripten\emcc.exe
EMRUN   = D:\emsdk\upstream\emscripten\emrun.exe
else
CC      = gcc
SDLINC  = /usr/local/include/SDL3
SDLLIB  = /usr/local/lib
LUO     = /usr/local/include
EXE     =
SYSLIBS = -lm -ldl -lpthread
endif

CFLAGS  = -Wall -std=c99 -Wpedantic -I$(SDLINC) -I$(LUO)
LDFLAGS = -L$(SDLLIB) -L$(LUO)
LDLIBS  = -lSDL3 -llua $(SYSLIBS)

WCFLAGS = -Wall -std=c99 -I$(LUO)

LUABASE = lapi.c lauxlib.c lbaselib.c lcode.c lcorolib.c lctype.c ldblib.c \
          ldebug.c ldo.c ldump.c lfunc.c lgc.c linit.c liolib.c llex.c \
          lmathlib.c lmem.c loadlib.c lobject.c lopcodes.c loslib.c \
          lparser.c lstate.c lstring.c lstrlib.c ltable.c ltablib.c \
          ltm.c lundump.c lutf8lib.c lvm.c lzio.c
LUASRC = $(foreach f,$(LUABASE),$(LUO)\$(f))

all: program

program: game.c
	$(CC) game.c -o program$(EXE) $(CFLAGS) $(LDFLAGS) $(LDLIBS)

test: test_logic.c
	$(CC) test_logic.c -o test$(EXE) $(CFLAGS) $(LDFLAGS) -llua $(SYSLIBS)
	./test$(EXE)

ifeq ($(OS),Windows_NT)
web: game.c $(LUASRC)
	$(EMCC) game.c $(LUASRC) -o game.html $(WCFLAGS) -sUSE_SDL=3 \
		-sALLOW_MEMORY_GROWTH=1 --preload-file game.lua

webrun: web
	$(EMRUN) game.html
endif
