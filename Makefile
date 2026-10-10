# AsasNetKernel build
#
#   make / make build  -> $(O)/libasas.a and the example $(O)/Alpha
#   make lib           -> $(O)/libasas.a only
#   make test          -> runs tests/Makefile
#   make clean         -> removes what this Makefile built
#
# Outputs go to $(O) (default build/), never next to the sources.
# Windows cross build: make CROSS_COMPILE=x86_64-w64-mingw32-

O             ?= build
CROSS_COMPILE ?=

CC      = $(CROSS_COMPILE)gcc
# gcc-ar loads the LTO plugin, so the archive indexes -flto objects.
AR      = $(CROSS_COMPILE)gcc-ar
CFLAGS  = -O3 -march=native -mtune=native -flto -funroll-loops -fomit-frame-pointer -DNDEBUG -Wall
LDFLAGS = -O3 -flto -march=native
LDLIBS  =

# Library code sees public and private headers; examples see only the
# public ones, like any user of the library.
LIBRARY_CPPFLAGS = -Iinclude -Isrc
PUBLIC_CPPFLAGS  = -Iinclude

# The target OS comes from the compiler, so native MinGW and cross
# builds both select the Windows sources.
ifneq ($(findstring mingw,$(shell $(CC) -dumpmachine)),)
TARGET_OS := windows
else
TARGET_OS := posix
endif

LIB_SRCS := src/core/kerror.c \
            src/mm/sys_alloc.c src/mm/net_buf.c src/mm/conn_pool.c \
            src/event/events.c src/event/backend/asas_epoll.c \
            src/net/socket.c src/net/checksum.c src/net/protocols/ipv4.c
EXAMPLE_SRCS := examples/tcp-server/main.c
EXE :=

ifeq ($(TARGET_OS),windows)
# asas_epoll.c is the only backend; on Windows it runs on wepoll.
LIB_SRCS += third_party/wepoll/wepoll.c
LDLIBS   += -lws2_32
EXE      := .exe
endif

LIB_OBJS     := $(LIB_SRCS:%.c=$(O)/obj/%.o)
EXAMPLE_OBJS := $(EXAMPLE_SRCS:%.c=$(O)/obj/%.o)
LIB          := $(O)/libasas.a
TARGET       := $(O)/Alpha$(EXE)

.PHONY: all build lib test clean

all: build

build: $(TARGET)

lib: $(LIB)

$(LIB): $(LIB_OBJS)
	$(AR) rcs $@ $^

$(TARGET): $(EXAMPLE_OBJS) $(LIB)
	$(CC) $(LDFLAGS) $(EXAMPLE_OBJS) $(LIB) $(LDLIBS) -o $@

$(O)/obj/src/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(LIBRARY_CPPFLAGS) $(CFLAGS) -c $< -o $@

# Only the event backend may include wepoll.h.
ifeq ($(TARGET_OS),windows)
$(O)/obj/src/event/backend/%.o: LIBRARY_CPPFLAGS += -Ithird_party/wepoll
endif

# Third-party code is built as shipped, without project include paths.
$(O)/obj/third_party/%.o: third_party/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/obj/examples/%.o: examples/%.c
	@mkdir -p $(@D)
	$(CC) $(PUBLIC_CPPFLAGS) $(CFLAGS) -c $< -o $@

test:
	$(MAKE) -C tests test

clean:
	rm -f $(LIB_OBJS) $(EXAMPLE_OBJS) $(LIB) $(TARGET)
