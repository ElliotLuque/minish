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
