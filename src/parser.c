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
