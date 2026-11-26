# Makefile for the wfile static library
#
#   make              build libwfile.a
#   make install      copy header + library to $(PREFIX)
#   make uninstall    remove them from $(PREFIX)
#   make clean        delete build files
#
# Default install location is ~/local. To install into MSYS2 instead:
#   make install PREFIX=/ucrt64

NAME    := wfile
LIB     := lib$(NAME).a

CC      := gcc
CFLAGS  := -Wall -Wextra -O2
AR      := ar
ARFLAGS := rcs

PREFIX  ?= $(HOME)/local
INCDIR  := $(PREFIX)/include/$(NAME)
LIBDIR  := $(PREFIX)/lib

SRCS    := $(wildcard *.c)
OBJS    := $(SRCS:.c=.o)
HDRS    := $(wildcard *.h)

.PHONY: all install uninstall clean

all: $(LIB)

$(LIB): $(OBJS)
	$(AR) $(ARFLAGS) $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

install: $(LIB)
	mkdir -p $(INCDIR) $(LIBDIR)
	cp $(HDRS) $(INCDIR)/
	cp $(LIB) $(LIBDIR)/

uninstall:
	rm -rf $(INCDIR)
	rm -f $(LIBDIR)/$(LIB)

clean:
	rm -f $(OBJS) $(LIB)