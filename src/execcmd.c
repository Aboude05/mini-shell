#include "execcmd.h"

job_tableau tableau_global;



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
                printf("\n[%d]  + done       !", job->id);
                print_command(job->l);
                printf("\n");
            }

            supprimer_job(tableau_global, *job);
        }
    }
    errno = saved_errno;
}

void sigint_handler(int sig){
    for (int i = 0; i<MAXJOBS;i++){
        if (tableau_global[i].status == JOB_FOREGROUND){
            Kill(-tableau_global[i].pid,SIGINT);
            break;
        }
    }
}

void sigtstp_handler(int sig){
    for (int i = 0; i<MAXJOBS;i++){
        if (tableau_global[i].status == JOB_FOREGROUND){
            Kill(-tableau_global[i].pid,SIGTSTP);
            printf("\n");
            break;
        }
    }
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
        setpgid(0, 0); // // child becomes group leader 
        execvp(cmd[0],cmd);
        fprintf(stderr, "%s: %s\n", cmd[0], strerror(errno));
        exit(EXIT_FAILURE);
    }
    else if( pid > 0){
        // if (!l->background){
        //     wait(NULL);
        // }
    }
    else{
        fprintf(stderr,"%s: commande not found\n",cmd[0]);
        quit();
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
            dup2(fd_in, 0);
            close(fd_in);
        }
        Close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        setpgid(0, 0); // leader 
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

void afficher_jobs(job_tableau tableau){
    for (int i = 0; i < MAXJOBS; i++) {

        if (tableau[i].status == JOB_BACKGROUND ||
            tableau[i].status == JOB_STOPPED) {

            job_t *job = &tableau[i];

            printf("[%d]  ", job->id);

            if (job->status == JOB_BACKGROUND)
                printf(" +  running    ");
            else if (job->status == JOB_STOPPED)
                printf(" +  stopped    ");

            print_command(job->l);
            printf("\n");
        }
    }
}
void fg(char **cmd){
    if (cmd[1] == NULL) {
        printf("fg: job id required\n");
        return;
    }

    int id;

    if (cmd[1][0] == '%'){
        id = atoi(cmd[1] + 1);
    }
    else{
        id = atoi(cmd[1]);
    }
    for (int i = 0; i < MAXJOBS; i++) {
        if (tableau_global[i].id == id &&
            tableau_global[i].status != JOB_UNUSED) {
            job_t *job = &tableau_global[i];
            job->status = JOB_FOREGROUND;
            printf("[%d]  +  running    ", job->id);
            print_command(job->l);
            printf("\n");
            Kill(job->pid, SIGCONT);
            while (numero_fg(tableau_global) != -1)
                sleep(1);
            return;
        }
    }
    printf("fg: job not found\n");
}

void bg(char **cmd){
    if (cmd[1] == NULL) {
        printf("bg: job id required\n");
        return;
    }
    int id;
    if (cmd[1][0] == '%'){ 
        id = atoi(cmd[1] + 1);
    }
    else{
        id = atoi(cmd[1]);
    }
    for (int i = 0; i < MAXJOBS; i++) {
        if (tableau_global[i].id == id &&
            tableau_global[i].status == JOB_STOPPED) {
            job_t *job = &tableau_global[i];
            job->status = JOB_BACKGROUND;
            printf("[%d]  +  resumed    ", job->id);
            print_command(job->l);
            printf("\n");
            Kill(job->pid, SIGCONT);
            return;
        }
    }

    printf("bg: job not found or not stopped\n");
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

void execution(struct cmdline *l){
    char ***seq = l->seq;
    int count = 0;
    while (seq[count]!=0){
        count++;
    }
    if (strcmp(seq[0][0],"quit") == 0){
        quit();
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

    pid_t pid;
    if (count == 1) {
        pid = simplecmd(l, 0);
    }
    else if (count == 2) {
        pid = two_pipes(l);
    }
    else {
        pid = multiple_pipes(l,count);
    }

    // now we have the PID of the job leader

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

