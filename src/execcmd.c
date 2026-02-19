#include "execcmd.h"


void quit(){
    pid_t pid = getpid();
    Kill(pid,SIGQUIT);
}   

void sigchild_handler(int sig){
    pid_t pid;
    int status;
    int saved_errno = errno;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0){
        //printf("\nCaught child\n");
    }
    errno = saved_errno;
}



void redirections(struct cmdline *l){
    if (l->in != NULL) {
        int fd_in = open(l->in, O_RDONLY); 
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
    char *commands[] = {"ls", "cat", "grep", "clear", "ps", "echo","sleep", NULL};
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
        if (!l->background){
            wait(NULL);
        }
    }
    else{
        fprintf(stderr,"%s: commande not found\n",cmd[0]);
        quit();
    }
}


void two_pipes(struct cmdline *l){
  pid_t pid1, pid2;
    int fd[2];
    pipe(fd);
    char **cmd1 = l->seq[0];
    char **cmd2 = l->seq[1];
    pid1 = Fork();
    if (pid1 == 0) {
        if (l->in != NULL) {
            int fd_in = open(l->in, O_RDONLY);
            dup2(fd_in, 0);
            close(fd_in);
        }
        Close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        execvp(cmd1[0],cmd1);
    }
    pid2 = Fork();
    if (pid2 == 0) {
        if (l->out != NULL) {
            int fd_out = open(l->out, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
            dup2(fd_out, 1);
            close(fd_out);
        }
        Close(fd[1]);
        dup2(fd[0], STDIN_FILENO);
        execvp(cmd2[0],cmd2);
    }
    else {
        Close(fd[1]);
        Close(fd[0]);
        if (!l->background){
        wait(NULL);
        wait(NULL);
    }
    }

}

void multiple_pipes(struct cmdline *l, int n){
    //we have one fork/commande, so per seq[something] 
    //sup n = long(seq)
    //each process between seq[1] and seq[n-1] so except first and last (because they only have in or out)
    //will have both in and out
    int fd[2];
    char ***seq = l->seq;
    char **cmd1 = seq[0];
    char **cmd_last = seq[n-1];
    char **cmd_mid;
    int prev_fd = -1;
    //we already have that n>2 (other cases handled) 
    //we realistaccly need n-1 pipes, y3ni in the loop, we need to remove one then continue 
    //first pipe (only stdout):
    pipe(fd);
    pid_t pid1 = Fork();
    if (pid1 == 0) {
        Close(fd[0]);
        Dup2(fd[1], STDOUT_FILENO); 
        Close(fd[1]);  
        execvp(cmd1[0], cmd1);
    }
    Close(fd[1]);
    prev_fd = fd[0];

    //between them, in and out: 
    for (int i = 1; i<n-1; i++){
        pipe(fd);
        pid_t pid_mid = Fork();
        if (pid_mid == 0) {
            cmd_mid = seq[i];
            Dup2(prev_fd, STDIN_FILENO);  
            Dup2(fd[1], STDOUT_FILENO); 
            if (prev_fd != -1){
                Close(prev_fd);
            } 
            Close(fd[0]);
            Close(fd[1]);
            execvp(cmd_mid[0], cmd_mid);
        }
        if (prev_fd != -1) {
            Close(prev_fd);
        }
        Close(fd[1]);
        prev_fd = fd[0];
    }

    //last pipe: 
    pid_t pid_last = Fork();
    if (pid_last == 0) {
        Dup2(prev_fd, STDIN_FILENO);  
        Close(prev_fd);
        execvp(cmd_last[0], cmd_last);
    }

    if (prev_fd != -1) {
        Close(prev_fd);
    }
   
//    for (int i = 0; i < n; i++){
//     wait(NULL);
//    }
    if (!l->background){
        while (wait(NULL)>0){}
    }

}


// void execution(struct cmdline *l){
//     char ***seq = l->seq;
//     for (int i = 0; seq[i]!=0; i++){
//         char **cmd = l->seq[i];
//         if (strcmp(cmd[0],"quit") == 0){
//             quit();
//         }
//         simplecmd(l,i);
//     }
// }

void execution(struct cmdline *l){
    char ***seq = l->seq;
    int count = 0;
    while (seq[count]!=0){
        count++;
    }
    if (strcmp(seq[0][0],"quit") == 0){
        quit();
    }
    if (count == 1) {
        simplecmd(l, 0);
    }
    else if (count == 2) {
        two_pipes(l);
    }
    else {
        multiple_pipes(l,count);
    }
}

