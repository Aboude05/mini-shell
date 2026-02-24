#ifndef __EXECCMD_H
#define __EXECCMD_H

#include <stdlib.h>
#include <readcmd.h>
#include "csapp.h"
#include <string.h>
#include <stdbool.h>
#include <fcntl.h>
#include <errno.h>
#include "jobs.h"

#define BUFSIZE 100

void quit();

void sigchild_handler(int sig);

void sigint_handler(int sig);

void sigtstp_handler(int sig);

void redirections(struct cmdline *l);

pid_t simplecmd(struct cmdline *l,int index_seq);

pid_t two_pipes(struct cmdline *l);

void print_command(struct cmdline *l);

struct cmdline* copy_cmdline(struct cmdline *src);

void execution(struct cmdline *l);


#endif