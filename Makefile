CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic
FONTES = src/main.c src/Lexico/*.c src/Sintatico/*.c src/Semantico/*.c

all:
	$(CC) $(CFLAGS) -o compilador $(FONTES)
