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

typedef struct {
    int last_status;
    bool should_exit;
} shell_state_t;

int parse_line(const char *line, pipeline_t *out_pipeline, char **err_msg);
void free_pipeline(pipeline_t *pipeline);

int execute_pipeline(const pipeline_t *pipeline, shell_state_t *shell);

bool is_builtin(const char *name);
int execute_builtin(shell_state_t *shell, char **argv);

void *xmalloc(size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

#endif
