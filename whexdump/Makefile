NAME    := whexdump
LIB     := lib$(NAME).a
EXE     := $(NAME).exe

CC      := gcc
CFLAGS  := -Wall -Wextra -O2
PREFIX  ?= $(HOME)/local

LIB_SRCS := $(filter-out main.c, $(wildcard *.c))
LIB_OBJS := $(LIB_SRCS:.c=.o)
HDRS     := $(wildcard *.h)

.PHONY: all install uninstall clean

all: $(LIB) $(EXE)

$(LIB): $(LIB_OBJS)
	ar rcs $@ $^

$(EXE): main.o $(LIB)
	$(CC) $(CFLAGS) main.o -L. -l$(NAME) -o $@

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

install: all
	mkdir -p $(PREFIX)/include/$(NAME) $(PREFIX)/lib $(PREFIX)/bin
	cp $(HDRS) $(PREFIX)/include/$(NAME)/
	cp $(LIB) $(PREFIX)/lib/
	cp $(EXE) $(PREFIX)/bin/

uninstall:
	rm -rf $(PREFIX)/include/$(NAME)
	rm -f $(PREFIX)/lib/$(LIB) $(PREFIX)/bin/$(EXE)

clean:
	rm -f *.o $(LIB) $(EXE)