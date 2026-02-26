#include "execcmd.h"
#include <wordexp.h>

job_tableau tableau_global;



void quit(){
    pid_t pid = getpid();
    Kill(pid,SIGQUIT);
}   

void sigchild_handler(int sig){
    pid_t pid;
    sigset_t block_set, prev_mask;
    Sigfillset(&block_set);
    Sigdelset(&block_set, SIGCHLD);
    Sigprocmask(SIG_BLOCK, &block_set, &prev_mask);
    int status;
    int saved_errno = errno;
    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0){
        //printf("\nCaught child\n");

        //added for jobs 
        job_t *job = find_job_by_pid(tableau_global, pid);

        if (job == NULL){
            continue;
        }

        if (WIFSTOPPED(status)) { //SIGSTP/SIGSTOP
            job->status = JOB_STOPPED;
        }
        else if (WIFEXITED(status) || WIFSIGNALED(status)) { //exit ou terminer  
            if (job->status == JOB_BACKGROUND) {
                printf("\n[%d]   done       !", job->id);
                print_command(job->l);
                printf("\n");
                printf("shell> ");
                fflush(stdout);
            }

            supprimer_job(tableau_global, *job);
        }
    }
    errno = saved_errno;
    Sigprocmask(SIG_SETMASK, &prev_mask, NULL);
}

void sigint_handler(int sig){
    sigset_t block_set, prev_mask;
    Sigfillset(&block_set);
    Sigdelset(&block_set, SIGINT);
    Sigprocmask(SIG_BLOCK, &block_set, &prev_mask);

    for (int i = 0; i<MAXJOBS;i++){
        if (tableau_global[i].status == JOB_FOREGROUND){
            Kill(-tableau_global[i].pid,SIGINT);
            printf("\n");
            break;
        }
    }

    Sigprocmask(SIG_SETMASK, &prev_mask, NULL);

}

void sigtstp_handler(int sig){
    sigset_t block_set, prev_mask;
    Sigfillset(&block_set);
    Sigdelset(&block_set, SIGTSTP);
    Sigprocmask(SIG_BLOCK, &block_set, &prev_mask);

    for (int i = 0; i<MAXJOBS;i++){
        if (tableau_global[i].status == JOB_FOREGROUND){
            Kill(-tableau_global[i].pid,SIGTSTP);
            printf("\n");
            job_t *job = &tableau_global[i];
            printf("shell: suspended  ");
            print_command(job->l);
            printf("\n");
            break;
        }
    }

    Sigprocmask(SIG_SETMASK, &prev_mask, NULL);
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

pid_t simplecmd(struct cmdline *l,int index_seq){
    char ***seq = l->seq;
    char **cmd = seq[index_seq];
    pid_t pid = Fork();
    if (pid == 0){
        redirections(l);
        setpgid(0, 0); // // child becomes group leader 
        execvp(cmd[0],cmd);
        if (errno == ENOENT) {
            fprintf(stderr, "%s: command not found\n", cmd[0]);
        } else {
            fprintf(stderr, "%s: %s\n", cmd[0], strerror(errno));
        }
        exit(EXIT_FAILURE);
    }
    return pid;
}


pid_t two_pipes(struct cmdline *l){
  pid_t pid1, pid2;
    int fd[2];
    pipe(fd);
    char **cmd1 = l->seq[0];
    char **cmd2 = l->seq[1];
    pid1 = Fork();
    if (pid1 == 0) {
        if (l->in != NULL) {
            int fd_in = open(l->in, O_RDONLY);
            if (fd_in < 0) { 
                fprintf(stderr, "%s: %s\n", l->in, strerror(errno));
                exit(EXIT_FAILURE);
            }
            Dup2(fd_in, 0);
            Close(fd_in);
        }
        Close(fd[0]);
        Dup2(fd[1], STDOUT_FILENO);
        setpgid(0, 0); // leader 
        execvp(cmd1[0],cmd1);
    }
    pid2 = Fork();
    if (pid2 == 0) {
        if (l->out != NULL) {
            int fd_out = open(l->out, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
            if (fd_out < 0){
                fprintf(stderr, "%s: %s\n", l->out, strerror(errno));
                exit(EXIT_FAILURE);
            }
            Dup2(fd_out, 1);
            Close(fd_out);
        }
        Close(fd[1]);
        Dup2(fd[0], STDIN_FILENO);
        setpgid(0, pid1); // joindre leader group
        execvp(cmd2[0],cmd2);
    }
    else {
        Close(fd[1]);
        Close(fd[0]);
    }
    return pid1; // The first process in pipeline becomes process group leader -> so pid1

}

pid_t multiple_pipes(struct cmdline *l, int n){
    int fd[2];
    char ***seq = l->seq;
    char **cmd1 = seq[0];
    char **cmd_last = seq[n-1];
    char **cmd_mid;
    int prev_fd = -1;

    //first pipe (only stdout):
    pipe(fd);
    pid_t pid1 = Fork();
    if (pid1 == 0) {
        Close(fd[0]);
        Dup2(fd[1], STDOUT_FILENO); 
        Close(fd[1]);  
        if (l->in != NULL) {
            int fd_in = open(l->in, O_RDONLY);
            if (fd_in < 0) { 
                fprintf(stderr, "%s: %s\n", l->in, strerror(errno));
                exit(EXIT_FAILURE);
            }
            Dup2(fd_in, STDIN_FILENO);
            Close(fd_in);
        }
        setpgid(0, 0);   // leader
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
            setpgid(0, pid_mid); // joindre leader group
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
        if (l->out != NULL) {
            int fd_out = open(l->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd_out < 0) {
                fprintf(stderr, "%s: %s\n", l->out, strerror(errno));
                exit(EXIT_FAILURE);
            }
            Dup2(fd_out, STDOUT_FILENO);
            Close(fd_out);
        }
        setpgid(0, pid_last); // joindre leader group
        execvp(cmd_last[0], cmd_last);
    }

    if (prev_fd != -1) {
        Close(prev_fd);
    }
    return pid1;
}

void print_command(struct cmdline *l){
    if (!l || !l->seq) return;

    for (int i = 0; l->seq[i] != NULL; i++) {
        for (int j = 0; l->seq[i][j] != NULL; j++) {
            printf("%s ", l->seq[i][j]);
        }
        if (l->seq[i + 1] != NULL)
            printf("| ");
    }
}



struct cmdline* copy_cmdline(struct cmdline *src){ // sert a faire un deep copy de la commande pour eviter le bug de faire print a la denriere commande listé
    if (!src) return NULL;

    struct cmdline *new = malloc(sizeof(struct cmdline));
    
    if (src->in) {new->in = strdup(src->in);}
    else {new->in = NULL;}

    if (src->out) {new->out = strdup(src->out);}
    else {new->out = NULL;}
    
    new->background = src->background;
    new->err = NULL;

    int seq_count = 0;
    while (src->seq[seq_count] != NULL) seq_count++;

    new->seq = malloc((seq_count + 1) * sizeof(char**));

    for (int i = 0; i < seq_count; i++) {
        int arg_count = 0;
        while (src->seq[i][arg_count] != NULL) arg_count++;
        new->seq[i] = malloc((arg_count + 1) * sizeof(char*));
        for (int j = 0; j < arg_count; j++)
            new->seq[i][j] = strdup(src->seq[i][j]);

        new->seq[i][arg_count] = NULL;
    }

    new->seq[seq_count] = NULL;

    return new;
}

void expand_command(char ***seq){
    for (int i = 0; seq[i] != NULL; i++) {
        char **old_args = seq[i];
        int j = 0;
        // nb d'arguments
        while (old_args[j] != NULL) j++;
        wordexp_t p;
        int flags = WRDE_NOCMD;
        // construire un temporary string depuis les arguments
        // wordexp fait le rest
        char buffer[1024] = "";
        for (int k = 0; k < j; k++) {
            strcat(buffer, old_args[k]);
            strcat(buffer, " ");
        }
        if (wordexp(buffer, &p, flags) != 0) {
            fprintf(stderr, "expansion error\n");
            continue;
        }
        // Allocate new argument list
        char **new_args = malloc((p.we_wordc + 1) * sizeof(char*));
        for (size_t k = 0; k < p.we_wordc; k++) {
            new_args[k] = strdup(p.we_wordv[k]);
        }
        new_args[p.we_wordc] = NULL;
        seq[i] = new_args;
        wordfree(&p);
    }
}

void execution(struct cmdline *l){
    char ***seq = l->seq;
    int count = 0;
    while (seq[count]!=0){
        count++;
    }
    if (strcmp(seq[0][0], "stop") == 0) {
        stop(seq[0]);
        return;
    }

    if (strcmp(seq[0][0],"quit") == 0){
        quit();
        return;
    }

    if (strcmp(seq[0][0], "jobs") == 0) {
        afficher_jobs(tableau_global);
        return;
    }

    if (strcmp(seq[0][0], "fg") == 0) {
        fg(seq[0]);
        return;
    }

    if (strcmp(seq[0][0], "bg") == 0) {
        bg(seq[0]);
        return;
    }

    if (strcmp(seq[0][0], "cd") == 0) {
        char *path = seq[0][1];

        if (path == NULL) {
            path = getenv("HOME");   // cd with no args -> go home
        }

        if (chdir(path) < 0) {
            fprintf(stderr, "%s: %s\n", path, strerror(errno));
        }

        return;
    }

    pid_t pid;
    if (count == 1) {
        expand_command(l->seq);
        pid = simplecmd(l, 0);
    }
    else if (count == 2) {
        expand_command(l->seq);
        pid = two_pipes(l);
    }
    else {
        expand_command(l->seq);
        pid = multiple_pipes(l,count);
    }

    // maintenant on a le PID of the job leader

    job_t job;
    job.pid = pid;
    job.id = generate_new_id(tableau_global);
    job.l = copy_cmdline(l);

    if (l->background) {
        job.status = JOB_BACKGROUND;
        ajouter_job(tableau_global, job);
        printf("[%d] %d\n", job.id, job.pid);
    }
    else {
        job.status = JOB_FOREGROUND;
        ajouter_job(tableau_global, job);
        while (numero_fg(tableau_global) != -1){ 
            sleep(1);
        }
    }
}

