CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LDFLAGS = -lssl -lcrypto -lpthread
TARGET = asas_server
SRCS = Debugging.c http.c encryption.c net.c communication.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run

