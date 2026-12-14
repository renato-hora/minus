CC = gcc
CFLAGS = -Wall -Wextra -std=c11
SRC = $(wildcard *.c)

.PHONY: all clean

all: minus

minus: $(SRC) $(wildcard *.h)
	$(CC) $(CFLAGS) $(SRC) -o minus

clean:
	rm -f minus minus.exe
