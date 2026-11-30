CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -g
PROGS   = sockpair userver uclient bounds tcpserver tcpclient

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

userver uclient tcpserver tcpclient: upper.h

test: all
	python3 test_examples.py

clean:
	rm -f $(PROGS) w14.sock
