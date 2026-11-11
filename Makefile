CC = cc
CFLAGS = -std=gnu11 -Wall -Wextra -O2
TARGET = mini_wget_c
OBJS = wgetX.o url.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

wgetX.o: wgetX.h url.h
url.o: url.h

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
