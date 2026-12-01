CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -g -pthread
LDLIBS  = -pthread
PROGS   = echosrv echocli thsrv chatsrv chatcli

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

echosrv thsrv: echo.h net.h
echocli chatsrv chatcli: net.h

clean:
	rm -f $(PROGS)
