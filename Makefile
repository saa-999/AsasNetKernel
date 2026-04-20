CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -Iinclude/net
LDFLAGS = -lssl -lcrypto -lpthread
TARGET = bin/asas_server

# Source files
SRCS = src/main.c \
       src/asas_config.c \
       src/encryption.c \
       src/http.c \
       src/net/asas_epoll.c \
       src/net/asas_connection.c

# Object files
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf bin

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
