#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include "minishell.h"
#include <stdio_ext.h>

int flag = 0;
int count_node = 0;
int echo_flag = 1;
int pid;

pid_node *head = NULL;
pid_node *tail = NULL;

void inset_first(pid_node **head,pid_node **tail, char *command, int stopped_pid)
{
    
    if(count_node == 10)
    {
        printf("Error :: list is full....\n");
        return;
    }
    count_node++;

    pid_node *new_node = malloc(sizeof(pid_node));
    if(!new_node)
    {
        perror("malloc \n");
        count_node--;
        return;
    }

    strncpy(new_node->command, command, sizeof(new_node->command)-1);
    new_node->command[sizeof(new_node->command) - 1] = '\0';
    new_node->pid = stopped_pid;
    new_node->next = NULL;
    new_node->prev = NULL;

    if(*head == NULL)
    {
        *head = new_node;
        *tail = new_node;
        return;
    }

    (*head)->prev = new_node;
    new_node->next = *head;
    *head = new_node;
}

/* Remove a job (by pid) once it has been resumed with fg/bg,
 * so the "list is full" counter reflects reality. */
void remove_job(int target_pid)
{
    pid_node *curr = head;
 
    while (curr != NULL)
    {
        if (curr->pid == target_pid)
        {
            if (curr->prev)
                curr->prev->next = curr->next;
            else
                head = curr->next;
 
            if (curr->next)
                curr->next->prev = curr->prev;
            else
                tail = curr->prev;
 
            free(curr);
            count_node--;
            return;
        }
        curr = curr->next;
    }
}
void echo(char *input_string, int status)
{
    if(strcmp(input_string, "fg") == 0)
    {
        if(head == NULL)
        {
            printf("-bash: fg: current: no such job\n");
            return;
        }

        int target_pid = head->pid;

        if (kill(target_pid, SIGCONT) == -1) 
        {
            if(errno == ESRCH)
                printf("-bash: fg: current: no such job\n");
            else
                perror("kill");
            return;
        }

        int job_no = count_node;

        char prt[100];
        strcpy(prt, head->command);

        remove_job(target_pid);
        printf("[%d]  %s\n", job_no, prt);


        int status_out;
        waitpid(target_pid, &status_out, WUNTRACED);
    }

    else if (strcmp(input_string, "bg") == 0)
    {
        if (head == NULL)
        {
            printf("-bash: bg: current: no such job\n");
            return;
        }
 
        int target_pid = head->pid;
 
        if (kill(target_pid, SIGCONT) == -1)
        {
            if (errno == ESRCH)
                printf("-bash: bg: current: no such job\n");
            else
                perror("kill");
            return;
        }

        int job_no = count_node;

        char prt[100];
        strcpy(prt, head->command);

        remove_job(target_pid);
        printf("[%d]  %s\n", job_no, prt);

        int status_out;
        waitpid(target_pid, &status_out, WUNTRACED);
    }
 
    else if (strcmp(input_string, "jobs") == 0)
    {
        if (head == NULL)
            return;
 
        pid_node *temp = tail;
        int i = 0;
 
        while (temp != NULL)
        {
            printf("[%d]   Pid -> %d    Stopped                 %s\n", i + 1, temp->pid, temp->command);
            temp = temp->prev;
            i++;
        }
    }
}
void signal_handler(int sig_num)
{
    if (sig_num == SIGINT)
    {
        if (flag == 1)
        {
            char *path = getcwd(NULL, 0);
            printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET ":" ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "$ ", prompt, path);
            free(path);
        }
    }

    if (sig_num == SIGTSTP)
    {
        if(echo_flag == 0)
        {
            inset_first(&head, &tail, input_string, pid);
            echo_flag = 1;
        }

        if (flag == 1)
        {
            char *path = getcwd(NULL, 0);
            printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET ":" ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "$ ", prompt, path);
            free(path);
        }
    }
}

void copy_change(char **prompt, char *input_string)
{
    char *str = strchr(input_string, '=');
    if(!str)
        return;
    str++;
    char *new_prompt = (char *)malloc(strlen(str) + 1);
    if (!new_prompt)
    {
        perror("malloc\n");
        return;
    }

    strcpy(new_prompt, str);
    free(*prompt);

    *prompt = new_prompt;
}

void scan_input(char **prompt, char *input_string)
{
    system("clear");
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    while (1)
    {
        /*when  you pass NULL as the buffer and 0 as the size, glibc's getcwd() will automatically malloc() a
        buffer just large enough to hold the path.*/
        char *path = getcwd(NULL, 0);

        // print prompt
        printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET ":" ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "$ ", *prompt, path);
        fflush(stdout);
        // read input_string

        if (fgets(input_string, 1023, stdin) == NULL)
        {
            free(path);
            clearerr(stdin);
            continue;
        }

        input_string[strcspn(input_string, "\n")] = '\0';

        if (input_string[0] == '\0')
        {
            free(path);
            continue;
        }

        // if input_string new "ps1="
        if (strncmp(input_string, "PS1=", 4) == 0)
        {

            copy_change(prompt, input_string);
            free(path);
            continue;
        }

        if(strcmp(input_string, "fg") == 0 || strcmp(input_string, "bg") == 0 || strcmp(input_string, "jobs") == 0)
        {
            echo(input_string, echo_flag);
            free(path);
            continue;
        }

        // by this we can get first of the input.
        char *cmd = get_command(input_string);
        // printf("%s\n", cmd);

        // it gives which command is that..
        int ret = check_command_type(cmd);

        if (ret == BUILTIN)
        {
            // builtin execution
            execute_internal_commands(input_string);
        }
        else if (ret == EXTERNAL)
        {
            // external execution
            extract_external_commands(input_string);
        }
        else
        {
            printf("%s: command not found\n", input_string);
        }

        free(path);
    }
}

char *get_command(char *input_string)
{
    // logic
    // why this means the orignal string will not change the strcpy will do the deepcopy..
   static char temp[100];

    strcpy(temp, input_string);
    return strtok(temp, " ");
}

int check_command_type(char *command)
{
    /*builtin command */
    char *builtins[] = {"echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let", "eval",
                        "set", "unset", "export", "declare", "typeset", "readonly", "getopts", "source",
                        "exit", "exec", "shopt", "caller", "true", "type", "hash", "bind", "help", NULL};

    static char *externals[] = {
        // Shells
        "bash", "dash", "rbash", "sh", "sh.distrib", "static-sh",

        // File and Directory Management
        "cat", "chacl", "chgrp", "chmod", "chown", "cp", "dir", "ln", "ls",
        "mkdir", "mknod", "mktemp", "mv", "pwd", "readlink", "rm", "rmdir",
        "touch", "vdir",

        // Text Editing and Viewing
        "ed", "less", "lessecho", "lessfile", "lesskey", "lesspipe", "more",
        "nano", "red", "rnano", "tailf",

        // Text Processing and Searching
        "egrep", "fgrep", "grep", "sed", "wc",

        // Archive and Storage
        "cpio", "tar",

        // Bzip2 Utilities
        "bunzip2", "bzcat", "bzcmp", "bzdiff", "bzegrep", "bzexe", "bzfgrep",
        "bzgrep", "bzip2", "bzip2recover", "bzless", "bzmore",

        // Gzip Utilities
        "gunzip", "gzexe", "gzip", "uncompress", "zcat", "zcmp", "zdiff",
        "zegrep", "zfgrep", "zforce", "zgrep", "zless", "zmore", "znew",

        // Disk and Mount Management
        "df", "findmnt", "lsblk", "mount", "mountpoint", "umount",

        // NTFS Utilities
        "lowntfs-3g", "ntfs-3g", "ntfs-3g.probe", "ntfs-3g.secaudit",
        "ntfs-3g.usermap", "ntfscat", "ntfsck", "ntfscluster", "ntfscmp",
        "ntfsdump_logfile", "ntfsfix", "ntfsinfo", "ntfsls", "ntfsmftalloc",
        "ntfsmove", "ntfstruncate", "ntfswipe",

        // Networking
        "dnsdomainname", "domainname", "hostname", "ip", "nc", "nc.openbsd",
        "netcat", "netstat", "nisdomainname", "ping", "ping6", "ss", "ypdomainname",

        // Process Management
        "fuser", "kill", "pidof", "ps",

        // User Sessions and Security
        "getfacl", "login", "loginctl", "setfacl", "su",

        // System Information and Maintenance
        "date", "dmesg", "kmod", "lsmod", "running-in-container", "sleep",
        "stty", "sync", "udevadm", "uname", "vmmouse_detect", "which",

        // Console and Keyboard Setup
        "chvt", "dumpkeys", "fgconsole", "kbd_mode", "loadkeys", "open",
        "openvt", "setfont", "setupcon", "unicode_start",

        // D-Bus and System Daemons
        "dbus-cleanup-sockets", "dbus-daemon", "dbus-uuidgen", "plymouth",
        "plymouth-upstart-bridge", "ulockmgr_server",

        // Scripting and Infrastructure Utilities
        "busybox", "dd", "echo", "false", "fusermount", "mt", "mt-gnu",
        "run-parts", "tempfile", "true", "whiptail",

        NULL};
    for (int i = 0; builtins[i] != NULL; i++)
    {
        if (strcmp(command, builtins[i]) == 0)
        {
            return BUILTIN;
        }
    }

    for (int i = 0; externals[i] != NULL; i++)
    {
        if (strcmp(command, externals[i]) == 0)
        {
            return EXTERNAL;
        }
    }

    return NO_COMMAND;
}

void extract_external_commands(char *external_commands)
{
    char *commands[20][20];
    char *cmd;
    int cmd_count = 0;

    char *outer_save, *inner_save;

    /*why the strtok insted of the strtok
    for example the input is "ls -l | wc -l"
    strtok -> ls -l in here the remaning it will lose on strtok_r(cmd, " ", &inner_save); this line in loop.
    strok_r -> ls -l it will save the | + 1 address in pointer..*/
    cmd = strtok_r(external_commands, "|", &outer_save);

    while (cmd != NULL)
    {
        while (*cmd == ' ')
        {
            cmd++;
        }

        int i = 0;
        inner_save = NULL;
        commands[cmd_count][i] = strtok_r(cmd, " ", &inner_save);
        while (commands[cmd_count][i] != NULL)
        {
            i++;
            commands[cmd_count][i] = strtok_r(NULL, " ", &inner_save);
        }
        commands[cmd_count][i] = NULL;
        cmd_count++;
        // it will return the address of the null+1..
        cmd = strtok_r(NULL, "|", &outer_save);
    }
    execute_pipeline(commands, cmd_count);
}

void execute_pipeline(char *commands[20][20], int cmd_count)
{
    int fd[2];
    int saved_stdin = dup(STDIN_FILENO);
    int input_fd = STDIN_FILENO;

    pid_t pids[20];

    for (int i = 0; i < cmd_count; i++)
    {
        
        if (i != cmd_count - 1)
        {
            if (pipe(fd) == -1)
            {
                perror("pipe");
                return;
            }
        }

        pids[i] = fork();

        if (pids[i] == -1)
        {
            perror("fork");
            return;
        }

        if (pids[i] > 0)
        {
            pid = pids[i];
            flag = 0;
            echo_flag = 0;

            if (i != cmd_count - 1)
            {
                close(fd[1]);
                dup2(fd[0], STDIN_FILENO);
                close(fd[0]);
            }
        }
        if (pids[i] == 0)
        {
            flag = 1;
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);

            /* Send output to next command */
            if (i != cmd_count - 1)
            {
                close(fd[0]);
                dup2(fd[1], STDOUT_FILENO);
                close(fd[1]);
            }

            execvp(commands[i][0], commands[i]);

            perror("execvp");
            exit(1);
        }
    }

    dup2(saved_stdin, STDIN_FILENO);
    close(saved_stdin);

    for (int i = 0; i < cmd_count; i++)
    {
        int status;

        waitpid(pids[i], &status, WUNTRACED);
    }
}

void execute_internal_commands(char *input_string)
{
    char *argv[20];
    int i = 0;

    /* Split input into words */
    argv[i] = strtok(input_string, " ");

    while (argv[i] != NULL)
    {
        i++;
        argv[i] = strtok(NULL, " ");
    }

    // 1) check "echo"
    // -> check "$$"?
    //  yes->getpid();
    //  check "$SHELL"
    //  getenv('SHELL');

    /* echo */
    if (strcmp(argv[0], "echo") == 0)
    {
        if (argv[1] == NULL)
        {
            printf("\n");
        }
        else if (strcmp(argv[1], "$$") == 0)
        {
            printf("%d\n", getpid());
        }
        else if (strcmp(argv[1], "$SHELL") == 0)
        {
            // getenv is system call it gives the path form /bin to end
            char *shell = getenv("SHELL");

            if (shell)
                printf("%s\n", shell);
        }
        else
        {
            for (int j = 1; argv[j] != NULL; j++)
            {
                printf("%s ", argv[j]);
            }
            printf("\n");
        }
    }

    /*2)check exit
        ->exit(0);
    */

    /* exit */
    else if (strcmp(argv[0], "exit") == 0)
    {
        // if we enter the only exit in terminal that perticular terminal will deleted
        exit(0);
    }

    /* 3)check "cd"
      ->chdir() ;
    */

    /* cd */
    else if (strcmp(argv[0], "cd") == 0)
    {
        if (argv[1] == NULL)
        {
            printf("cd: missing operand\n");
            return;
        }

        if (chdir(argv[1]) == -1)
        {
            perror("cd");
        }
    }

    /* 4)check "PWD"
      ->getcwd();
    */

    /* pwd */
    else if (strcmp(argv[0], "pwd") == 0)
    {
        char cwd[1024];

        // getcwd is a system call it gives the full pathname that is the current working director
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("%s\n", cwd);
        else
            perror("getcwd");
    }

    else
    {
        printf("Builtin command\n");
    }
}