CC = gcc
CFLAGS = -I include -O3 -march=native -mtune=native -flto -funroll-loops -fomit-frame-pointer -DNDEBUG -Wall
LDFLAGS = -O3 -flto -march=native
TARGET = Alpha

UNAME_S := $(shell uname -s)

SRCS := $(shell find src -name '*.c' ! -name '*~' ! -name '#*#')

ifeq ($(UNAME_S),Linux)
SRCS := $(filter-out src/event/model/wepoll/%,$(SRCS))
else
SRCS := $(filter-out src/event/model/epoll/%,$(SRCS))
endif

OBJS := $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
