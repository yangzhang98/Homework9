CC = gcc
CFLAGS = -Wall -Wextra -g
PROGS = mystat myls mytail myfind

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS)
