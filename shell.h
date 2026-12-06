#ifndef SHELL_H
#define SHELL_H

#include "types.h"

/*
 * Execute a command line from the serial console.
 * Returns 1 if the command was recognized and handled, 0 if the caller
 * should treat the input as ordinary text.
 */
int shell_execute(const char *input);

/* Individual commands, exposed so they can be reused/tested separately. */
void shell_cmd_ps(void);
void shell_cmd_ticks(void);
void shell_cmd_spawn(void);
void shell_cmd_run(void);
void shell_cmd_help(void);

#endif
