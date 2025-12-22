#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minish.h"

typedef struct {
    char **items;
    int count;
    int cap;
} token_list_t;

static void add_token(token_list_t *tokens, const char *value) {
    if (tokens->count == tokens->cap) {
        tokens->cap = tokens->cap == 0 ? 8 : tokens->cap * 2;
        tokens->items = xrealloc(tokens->items, sizeof(char *) * tokens->cap);
    }
    tokens->items[tokens->count++] = xstrdup(value);
}

static void free_tokens(token_list_t *tokens) {
    for (int i = 0; i < tokens->count; ++i) {
        free(tokens->items[i]);
    }
    free(tokens->items);
}

static bool is_op_char(char c) {
    return c == '|' || c == '<' || c == '>';
}

static int tokenize(const char *line, token_list_t *tokens, char **err_msg) {
    size_t i = 0;
    size_t n = strlen(line);

    while (i < n) {
        while (i < n && isspace((unsigned char) line[i])) {
            i++;
        }
        if (i >= n) {
            break;
        }

        if (line[i] == '|') {
            add_token(tokens, "|");
            i++;
            continue;
        }

        if (line[i] == '<') {
            add_token(tokens, "<");
            i++;
            continue;
        }

        if (line[i] == '>') {
            if (i + 1 < n && line[i + 1] == '>') {
                add_token(tokens, ">>");
                i += 2;
            } else {
                add_token(tokens, ">");
                i++;
            }
            continue;
        }

        if (line[i] == '\'' || line[i] == '"') {
            char quote = line[i++];
            size_t start = i;
            while (i < n && line[i] != quote) {
                i++;
            }
            if (i >= n) {
                *err_msg = xstrdup("Comillas sin cerrar");
                return -1;
            }
            size_t len = i - start;
            char *tmp = xmalloc(len + 1);
            memcpy(tmp, line + start, len);
            tmp[len] = '\0';
            add_token(tokens, tmp);
            free(tmp);
            i++;
            continue;
        }

        size_t start = i;
        while (i < n && !isspace((unsigned char) line[i]) && !is_op_char(line[i])) {
            i++;
        }
        size_t len = i - start;
        char *tmp = xmalloc(len + 1);
        memcpy(tmp, line + start, len);
        tmp[len] = '\0';
        add_token(tokens, tmp);
        free(tmp);
    }

    return 0;
}

static void init_command(command_t *cmd) {
    cmd->argv = NULL;
    cmd->argc = 0;
    cmd->input_file = NULL;
    cmd->output_file = NULL;
    cmd->append_output = false;
}

static void free_command(command_t *cmd) {
    for (int i = 0; i < cmd->argc; ++i) {
        free(cmd->argv[i]);
    }
    free(cmd->argv);
    free(cmd->input_file);
    free(cmd->output_file);
    init_command(cmd);
}

static void add_argv(command_t *cmd, const char *arg) {
    cmd->argv = xrealloc(cmd->argv, sizeof(char *) * (cmd->argc + 2));
    cmd->argv[cmd->argc++] = xstrdup(arg);
    cmd->argv[cmd->argc] = NULL;
}

static int parse_tokens(token_list_t *tokens, pipeline_t *pipeline, char **err_msg) {
    if (tokens->count == 0) {
        pipeline->commands = NULL;
        pipeline->count = 0;
        return 0;
    }

    pipeline->commands = NULL;
    pipeline->count = 0;

    command_t current;
    init_command(&current);

    for (int i = 0; i < tokens->count; ++i) {
        char *tok = tokens->items[i];

        if (strcmp(tok, "|") == 0) {
            if (current.argc == 0) {
                *err_msg = xstrdup("Pipe sin comando");
                free_command(&current);
                free_pipeline(pipeline);
                return -1;
            }
            pipeline->commands = xrealloc(pipeline->commands, sizeof(command_t) * (pipeline->count + 1));
            pipeline->commands[pipeline->count++] = current;
            init_command(&current);
            continue;
        }

        if (strcmp(tok, "<") == 0) {
            if (i + 1 >= tokens->count || strcmp(tokens->items[i + 1], "|") == 0) {
                *err_msg = xstrdup("Falta archivo para redireccion de entrada");
                free_command(&current);
                free_pipeline(pipeline);
                return -1;
            }
            if (current.input_file != NULL) {
                *err_msg = xstrdup("Redireccion de entrada duplicada");
                free_command(&current);
                free_pipeline(pipeline);
                return -1;
            }
            current.input_file = xstrdup(tokens->items[++i]);
            continue;
        }

        if (strcmp(tok, ">") == 0 || strcmp(tok, ">>") == 0) {
            if (i + 1 >= tokens->count || strcmp(tokens->items[i + 1], "|") == 0) {
                *err_msg = xstrdup("Falta archivo para redireccion de salida");
                free_command(&current);
                free_pipeline(pipeline);
                return -1;
            }
            if (current.output_file != NULL) {
                *err_msg = xstrdup("Redireccion de salida duplicada");
                free_command(&current);
                free_pipeline(pipeline);
                return -1;
            }
            current.output_file = xstrdup(tokens->items[++i]);
            current.append_output = strcmp(tok, ">>") == 0;
            continue;
        }

        add_argv(&current, tok);
    }

    if (current.argc == 0) {
        *err_msg = xstrdup("Comando incompleto al final");
        free_command(&current);
        free_pipeline(pipeline);
        return -1;
    }

    pipeline->commands = xrealloc(pipeline->commands, sizeof(command_t) * (pipeline->count + 1));
    pipeline->commands[pipeline->count++] = current;
    return 0;
}

int parse_line(const char *line, pipeline_t *out_pipeline, char **err_msg) {
    token_list_t tokens = {0};
    *err_msg = NULL;

    if (tokenize(line, &tokens, err_msg) != 0) {
        free_tokens(&tokens);
        return -1;
    }

    int rc = parse_tokens(&tokens, out_pipeline, err_msg);
    free_tokens(&tokens);
    return rc;
}

void free_pipeline(pipeline_t *pipeline) {
    for (int i = 0; i < pipeline->count; ++i) {
        command_t *cmd = &pipeline->commands[i];
        for (int a = 0; a < cmd->argc; ++a) {
            free(cmd->argv[a]);
        }
        free(cmd->argv);
        free(cmd->input_file);
        free(cmd->output_file);
    }
    free(pipeline->commands);
    pipeline->commands = NULL;
    pipeline->count = 0;
}
