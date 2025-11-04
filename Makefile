CC = cc
CFLAGS = -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L -Iinclude
LDFLAGS =

SRC = src/main.c src/parser.c src/executor.c src/builtins.c src/utils.c
OBJ = $(SRC:.c=.o)

TARGET = minish

.PHONY: all clean
