#ifndef MINISH_H
#define MINISH_H

#define _POSIX_C_SOURCE 200809L

#include <stddef.h>
#include <stdbool.h>

typedef struct {
    char **argv;
    int argc;
    char *input_file;
    char *output_file;
    bool append_output;
} command_t;

typedef struct {
    command_t *commands;
    int count;
} pipeline_t;
