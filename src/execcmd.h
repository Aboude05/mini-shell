#ifndef __EXECCMD_H
#define __EXECCMD_H

#include <stdlib.h>
#include <readcmd.h>
#include "csapp.h"
#include <string.h>
#include <stdbool.h>
#include <fcntl.h>
#include <errno.h>



void quit();

void redirections(struct cmdline *l);

void simplecmd(struct cmdline *l,int index_seq);

void execution(struct cmdline *l);


#endif