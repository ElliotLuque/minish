#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "minish.h"

static int apply_redirections(const command_t *cmd) {
    if (cmd->input_file != NULL) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "%s: %s\n", cmd->input_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }

    if (cmd->output_file != NULL) {
        int flags = O_CREAT | O_WRONLY;
        flags |= cmd->append_output ? O_APPEND : O_TRUNC;
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "%s: %s\n", cmd->output_file, strerror(errno));
            return -1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }

    return 0;
}

static int run_single_builtin(const command_t *cmd, shell_state_t *shell) {
    int in_copy = dup(STDIN_FILENO);
    int out_copy = dup(STDOUT_FILENO);
    if (in_copy < 0 || out_copy < 0) {
        perror("dup");
        if (in_copy >= 0) {
            close(in_copy);
        }
        if (out_copy >= 0) {
            close(out_copy);
        }
        return 1;
    }

    if (apply_redirections(cmd) != 0) {
        dup2(in_copy, STDIN_FILENO);
        dup2(out_copy, STDOUT_FILENO);
        close(in_copy);
        close(out_copy);
        return 1;
    }

    int status = execute_builtin(shell, cmd->argv);

    if (dup2(in_copy, STDIN_FILENO) < 0 || dup2(out_copy, STDOUT_FILENO) < 0) {
        perror("dup2");
    }
    close(in_copy);
    close(out_copy);
    return status;
}

int execute_pipeline(const pipeline_t *pipeline, shell_state_t *shell) {
    if (pipeline->count == 0) {
        return 0;
    }

    if (pipeline->count == 1 && pipeline->commands[0].argc > 0 && is_builtin(pipeline->commands[0].argv[0])) {
        return run_single_builtin(&pipeline->commands[0], shell);
    }

    pid_t *pids = xmalloc(sizeof(pid_t) * pipeline->count);
    int prev_read = -1;
    int started = 0;

    for (int i = 0; i < pipeline->count; ++i) {
        int pipefd[2] = {-1, -1};
        bool needs_pipe = i < pipeline->count - 1;

        if (needs_pipe && pipe(pipefd) != 0) {
            perror("pipe");
            if (prev_read != -1) {
                close(prev_read);
            }
            for (int j = 0; j < started; ++j) {
                waitpid(pids[j], NULL, 0);
            }
            free(pids);
            return 1;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            if (pipefd[0] != -1) {
                close(pipefd[0]);
            }
            if (pipefd[1] != -1) {
                close(pipefd[1]);
            }
            if (prev_read != -1) {
                close(prev_read);
            }
            for (int j = 0; j < started; ++j) {
                waitpid(pids[j], NULL, 0);
            }
            free(pids);
            return 1;
        }

        if (pid == 0) {
            signal(SIGINT, SIG_DFL);

            if (prev_read != -1) {
                if (dup2(prev_read, STDIN_FILENO) < 0) {
                    perror("dup2");
                    _exit(1);
                }
            }

            if (needs_pipe) {
                if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
                    perror("dup2");
                    _exit(1);
                }
            }

            if (pipefd[0] != -1) {
                close(pipefd[0]);
            }
            if (pipefd[1] != -1) {
                close(pipefd[1]);
            }
            if (prev_read != -1) {
                close(prev_read);
            }

            if (apply_redirections(&pipeline->commands[i]) != 0) {
                _exit(1);
            }

            if (is_builtin(pipeline->commands[i].argv[0])) {
                int st = execute_builtin(shell, pipeline->commands[i].argv);
                _exit(st);
            }

            execvp(pipeline->commands[i].argv[0], pipeline->commands[i].argv);
            fprintf(stderr, "%s: %s\n", pipeline->commands[i].argv[0], strerror(errno));
            _exit(127);
        }

        pids[i] = pid;
        started++;

        if (prev_read != -1) {
            close(prev_read);
        }
        if (pipefd[1] != -1) {
            close(pipefd[1]);
        }
        prev_read = pipefd[0];
    }

    if (prev_read != -1) {
        close(prev_read);
    }

    int final_status = 0;
    for (int i = 0; i < pipeline->count; ++i) {
        int st = 0;
        if (waitpid(pids[i], &st, 0) < 0) {
            perror("waitpid");
            final_status = 1;
            continue;
        }
        if (i == pipeline->count - 1) {
            if (WIFEXITED(st)) {
                final_status = WEXITSTATUS(st);
            } else if (WIFSIGNALED(st)) {
                final_status = 128 + WTERMSIG(st);
            } else {
                final_status = 1;
            }
        }
    }

    free(pids);
    return final_status;
}
