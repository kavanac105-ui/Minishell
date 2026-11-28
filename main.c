#include <stdio.h>
#include <string.h>
#include "minishell.h"

/*
Name: Kavana C
Project: Minishell
Submission Date: 31/10/2026
Description:--
This project implements a simplified UNIX shell (Minishell) using the C programming
language. Minishell replicates core functionalities of shells like bash, including
command parsing, execution of external programs via fork and execve, built-in commands
(cd, echo, pwd, export, unset, env, exit), I/O redirections (<, >, >>, <<), and pipelines
(|) for chaining multiple commands. It handles environment variable expansion, quote
parsing, and signal handling (SIGINT, SIGQUIT) to closely mimic real shell behavior.
The system demonstrates practical applications of process management, file descriptor
manipulation, and low-level system programming concepts.
*/

char *prompt;
char input_string[1024];

int main()
{
    prompt = strdup("minishell");
    scan_input(&prompt, input_string);
    free(prompt);
}