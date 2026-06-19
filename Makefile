CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2
LDFLAGS =
TARGET  = hangman

.PHONY: all clean

all: $(TARGET)

$(TARGET): hangman.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGET)

