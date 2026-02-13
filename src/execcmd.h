#ifndef __EXECCMD_H
#define __EXECCMD_H

#include <stdlib.h>
#include <readcmd.h>
#include "csapp.h"
#include <string.h>
#include <stdbool.h>


void quit();

void commadansimple(struct cmdline *l,int index_seq);

void execution(struct cmdline *l);


#endif