CC = gcc
CFLAGS = -Wall -Wextra
SRC = $(wildcard *.c)

minus: $(SRC) $(wildcard *.h)
	$(CC) $(CFLAGS) $(SRC) -o minus

clean:
	rm -f minus minus.exe