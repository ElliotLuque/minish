#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "minish.h"

static volatile sig_atomic_t got_sigint = 0;

static void handle_sigint(int sig) {
    (void) sig;
    got_sigint = 1;
}

int main(void) {
    shell_state_t shell = {
        .last_status = 0,
        .should_exit = false,
    };

    struct sigaction sa = {0};
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
