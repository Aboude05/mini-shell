/*
 * Copyright (C) 2002, Simon Nieuviarts
 */

#include <stdio.h>
#include <stdlib.h>
#include "readcmd.h"
#include "csapp.h"
#include "execcmd.h"


int main()
{
	Signal(SIGINT, sigint_handler);
	Signal(SIGTSTP, sigtstp_handler);
	Signal(SIGCHLD, sigchild_handler);
	init_tableau(tableau_global);
	while (1) {
		struct cmdline *l;
		printf("shell> ");
		l = readcmd();

		/* If input stream closed, normal termination */
		if (!l) {
			printf("exit\n");
			exit(0);
		}

		if (l->err) {
			/* Syntax error, read another command */
			printf("error: %s\n", l->err);
			continue;
		}

		if (l->in) printf("in: %s\n", l->in);
		if (l->out) printf("out: %s\n", l->out);

		if (!l->seq || !l->seq[0]){
			continue;
		}
		execution(l);
		
	}

}
