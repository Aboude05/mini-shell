#include "execcmd.h"


void quit(){
    pid_t pid = getpid();
    Kill(pid,SIGQUIT);
}   


void redirections(struct cmdline *l){
    if (l->in != NULL) {
        int fd_in = open(l->in, O_RDONLY,0); 
        if (fd_in < 0) { // cet verification est probablement unitile pour Open de csapp, seulement pour open, car si fd_in < 0 le Open va directement sprtir avec unix error
            fprintf(stderr, "%s: %s\n", l->in, strerror(errno));
            exit(EXIT_FAILURE);
        }
        Dup2(fd_in, STDIN_FILENO);
        Close(fd_in);
    }
    if (l->out != NULL) {
        int fd_out = open(l->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd_out < 0) {
            fprintf(stderr, "%s: %s\n", l->out, strerror(errno));
            exit(EXIT_FAILURE);
        }
        Dup2(fd_out, STDOUT_FILENO);
        Close(fd_out);
    }

}

void simplecmd(struct cmdline *l,int index_seq){
    char ***seq = l->seq;
    char *commands[] = {"ls", "cat", "grep", "clear", NULL};
    bool exists = false;
    char **cmd = seq[index_seq];
    for (int i = 0; commands[i]!= NULL; i++){
        if (strcmp(commands[i], cmd[0]) == 0){
            exists = true;
            break;
        }
    }
    pid_t pid = Fork();
    if ((exists) && pid == 0){
        redirections(l);
        execvp(cmd[0],cmd);
        fprintf(stderr, "%s: %s\n", cmd[0], strerror(errno));
        exit(EXIT_FAILURE);
    }
    else if( pid > 0){
        wait(NULL); //pere waiting 
    }
    else{
        fprintf(stderr,"%s: commande not found\n",cmd[0]);
        quit();
    }
}



void execution(struct cmdline *l){
    char ***seq = l->seq;
    for (int i = 0; seq[i]!=0; i++){
        char **cmd = l->seq[i];
        if (strcmp(cmd[0],"quit") == 0){
            quit();
        }
        simplecmd(l,i);
    }
}

