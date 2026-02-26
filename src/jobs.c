#include "jobs.h"
#include "execcmd.h"

int premier_case_libre(job_tableau tableau){
    int res = -1;
    for (int i = 0; i<MAXJOBS; i++){
        if (tableau[i].status == JOB_UNUSED){
            res = i;
            break;
        }
    }
    return res;
}


int numero_fg(job_tableau tableau){
    for (int i = 0; i < MAXJOBS; i++) {
        if (tableau[i].status == JOB_FOREGROUND)
            return tableau[i].id;
    }
    //fprintf(stderr,"no job en premier plan");
    return -1;  
}




void ajouter_job(job_tableau tableau, job_t job_a_ajouter){
    int libre = premier_case_libre(tableau);
    if (libre < 0){ // maybe find a better check?
        fprintf(stderr,"pas de place dans le tableau, max 10 jobs");
        return;
    }   
    tableau[libre] = job_a_ajouter;
}

void supprimer_job(job_tableau tableau, job_t job_a_supprimer){
    for (int i = 0; i<MAXJOBS; i++){
        if (tableau[i].id == job_a_supprimer.id  && tableau[i].status != JOB_UNUSED){
            tableau[i].status = JOB_UNUSED;
            tableau[i].l = NULL;
            tableau[i].pid = -1;
            tableau[i].id = 0;
            return;
        }
    }
    // the job isnt in the list:
    fprintf(stderr,"job non trouvé");
}

void init_tableau(job_tableau tableau){
    for (int i = 0; i<MAXJOBS; i++){
        tableau[i].status = JOB_UNUSED;
        tableau[i].l = NULL;
        tableau[i].pid = -1;
        tableau[i].id = 0;
    }
}

int generate_new_id(job_tableau tableau){ // we can simply do an incrementation with a static variable, but this is better so we can have the smallest one available always
    int max = 0;
    for (int i = 0; i < MAXJOBS; i++) {
        if (tableau[i].status != JOB_UNUSED && tableau[i].id > max){ 
            max = tableau[i].id;
        }
    }
    return max + 1;
}


job_t* find_job_by_pid(job_tableau tableau, pid_t pid){
    for (int i = 0; i < MAXJOBS; i++) {
        if (tableau[i].pid == pid &&
            tableau[i].status != JOB_UNUSED)
            return &tableau[i];
    }
    return NULL;
}


void afficher_jobs(job_tableau tableau){
    for (int i = 0; i < MAXJOBS; i++) {

        if (tableau[i].status == JOB_BACKGROUND ||
            tableau[i].status == JOB_STOPPED) {

            job_t *job = &tableau[i];

            printf("[%d]  ", job->id);

            if (job->status == JOB_BACKGROUND){
                printf("   running    ");
            }
               
            else if (job->status == JOB_STOPPED){
                printf("   stopped    ");
            }
                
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
            printf("[%d]    running    ", job->id);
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
            printf("[%d]    resumed    ", job->id);
            print_command(job->l);
            printf("\n");
            Kill(job->pid, SIGCONT);
            return;
        }
    }

    printf("bg: job not found or not stopped\n");
}

void stop(char **cmd){
    if (cmd[1] == NULL){
        printf("stop: job id required\n");
        return;
    }
    int id; 
    if (cmd[1][0] == '%'){
        id = atoi(cmd[1] + 1);
    }
    else{
        id = atoi(cmd[1]);
    }
    for (int i = 0; i<MAXJOBS;i++){
        if (tableau_global[i].id == id && (tableau_global[i].status == JOB_BACKGROUND || tableau_global[i].status == JOB_FOREGROUND)){
            job_t *job = &tableau_global[i];
            job->status = JOB_STOPPED;
            printf("[%d]    stopped    ", job->id);
            print_command(job->l);
            printf("\n");
            Kill(job->pid, SIGTSTP);
            return;
        }
    }
}