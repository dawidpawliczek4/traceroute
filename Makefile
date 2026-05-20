CC      = gcc
CFLAGS  = -std=gnu17 -Wall -Wextra -O2
TARGET  = traceroute
SRCS    = main.c net.c helpers.c
OBJS    = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS)

distclean: clean
	rm -f $(TARGET)

.PHONY: clean distclean