#ifndef __EXECCMD_H
#define __EXECCMD_H

#include <stdlib.h>
#include <readcmd.h>
#include "csapp.h"
#include <string.h>
#include <stdbool.h>
#include <fcntl.h>
#include <errno.h>

#define BUFSIZE 100



void quit();

void sigchild_handler(int sig);

void redirections(struct cmdline *l);

void simplecmd(struct cmdline *l,int index_seq);

void two_pipes(struct cmdline *l);

void execution(struct cmdline *l);


#endif