CC = gcc
CFLAGS = -Wall -Wextra

.PHONY: run clean

toolkit: toolkit.c
	$(CC) $(CFLAGS) toolkit.c -o toolkit

run: toolkit
	./toolkit

clean:
	rm -f toolkit sample.txt
