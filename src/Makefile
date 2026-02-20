.PHONY: all, clean

# Disable implicit rules
.SUFFIXES:

CC = gcc
CFLAGS = -Wall -Werror -Wno-deprecated
LDFLAGS =

# Note: -lnsl does not seem to work on Mac OS but will
# probably be necessary on Solaris for linking network-related functions 
#LIBS += -lsocket -lnsl -lrt
LIBS += -lpthread

INCLUDE = csapp.h readcmd.h execcmd.h jobs.h
OBJS = csapp.o readcmd.o execcmd.o jobs.o
INCLDIR = -I.

PROGS = shell

all: $(PROGS)

%.o: %.c $(INCLUDE)
	$(CC) $(CFLAGS) $(INCLDIR) -c -o $@ $<

%: %.o $(OBJS)
	$(CC) -o $@ $(LDFLAGS) $^ $(LIBS)

clean:
	rm -f $(PROGS) *.o
