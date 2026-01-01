#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "minish.h"

bool is_builtin(const char *name) {
    if (name == NULL) {
        return false;
    }
    return strcmp(name, "cd") == 0 ||
           strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0 ||
           strcmp(name, "echo") == 0;
}

static int builtin_cd(char **argv) {
    const char *target = argv[1];
    if (target == NULL) {
        target = getenv("HOME");
        if (target == NULL) {
            fprintf(stderr, "cd: HOME no esta definido\n");
            return 1;
        }
    }

    if (chdir(target) != 0) {
        fprintf(stderr, "cd: %s: %s\n", target, strerror(errno));
        return 1;
    }
    return 0;
}

static int builtin_pwd(void) {
    char *cwd = getcwd(NULL, 0);
    if (cwd == NULL) {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    free(cwd);
    return 0;
}

static int builtin_echo(char **argv) {
    int i = 1;
    bool no_newline = false;
    bool first = true;

    if (argv[i] != NULL && strcmp(argv[i], "-n") == 0) {
        no_newline = true;
        i++;
    }

    for (; argv[i] != NULL; ++i) {
        if (!first) {
            putchar(' ');
        }
        fputs(argv[i], stdout);
        first = false;
    }

    if (!no_newline) {
        putchar('\n');
    }
    return 0;
}

static int builtin_exit(shell_state_t *shell, char **argv) {
