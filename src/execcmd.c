#include "execcmd.h"

// void quit_handler(){

// }
void quit(){
    pid_t pid = getpid();
    Kill(pid,SIGQUIT);
    //Signal(SIGQUIT, quit_handler);
}   


void redirections(struct cmdline *l){
    if (l->in != NULL) {
        int fd_in = open(l->in, O_RDONLY);
        dup2(fd_in, 0);
        close(fd_in);
    }
    if (l->out != NULL) {
        int fd_out = open(l->out, O_WRONLY | O_CREAT);
        dup2(fd_out, 1);
        close(fd_out);
    }

}

void commadansimple(struct cmdline *l,int index_seq){
    char ***seq = l->seq;
    char *commands[] = {"ls", "cat", "grep", "clear", "fg", "bg", NULL};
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
        perror("exec failed");
        exit(EXIT_FAILURE);
    }
    else if( pid > 0){
        wait(NULL); //pere waiting 
    }
    else{
        printf("\ncommande introuvable: %s",cmd[0]);
    }
}



void execution(struct cmdline *l){
    char ***seq = l->seq;
    for (int i = 0; seq[i]!=0; i++){
        char **cmd = l->seq[i];
        if (strcmp(cmd[0],"quit") == 0){
            quit();
        }
        commadansimple(l,i);
    }
}

