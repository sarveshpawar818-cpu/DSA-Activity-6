CC = gcc

all:
	$(CC) -O2 -Wall -o ticket_counter.exe ticket_counter.c

clean:
	rm -f ticket_counter ticket_counter.exe
