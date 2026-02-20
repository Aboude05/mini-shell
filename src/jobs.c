#include "jobs.h"
#include "execcmd.h"

int premier_case_libre(job_tableau tableau){
    int res = -1;
    for (int i = 0; i<MAXJOBS; i++){
        if (tableau[i].status == JOB_UNUSED){
            res = i;
        }
    }
    return res;
}

int numero_fg(job_t job){
    if (job.id > 0){
        if (job.status == JOB_RUNNING){
            return job.id;
        }
        else {
            fprintf(stderr,"no job en premmier plan"); 
            return -1;
        }
    }
    else{
        fprintf(stderr,"no job");
        return -1;
    }
    
}

void ajouter_job(job_tableau tableau, job_t job_a_ajouter){
    int libre = premier_case_libre(tableau);
    if (libre < 0){ // maybe find a better check?
        fprintf(stderr,"pas de place dans le tableau, max 10 jobs");
        return;
    }   
    tableau[libre] = job_a_ajouter;
    // int pid = job_a_ajouter.pid;
    // job_status_t state = job_a_ajouter.status;
    // int id = job_a_ajouter.id;
    // struct cmdline *l = job_a_ajouter.l;
    // tableau[libre].status = state;
    // tableau[libre].id = id;
    // tableau[libre].pid = pid;
    // tableau[libre].l = l;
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
    fprintf(stderr,"le job n'est pas present");
}

void init_tableau(job_tableau tableau){
    for (int i = 0; i<MAXJOBS; i++){
        tableau[i].status = JOB_UNUSED;
        tableau[i].l = NULL;
        tableau[i].pid = -1;
        tableau[i].id = 0;
    }
}

void arret_premier_plan(job_t job, int sig){
    // arret d'etre en premier plan : soit SIGSTOP/SIGTSTP, soit exit, soit traitent de signal; handler alors?
    // en tout cas SIGCHILD va être envoyé, alors on poura peut être combiné ces choix
    if ((sig == SIGSTOP) || (sig == SIGTSTP)){
        job.status = JOB_STOPPED;
        printf("STOPPED...");
    }
    else if (sig == WIFEXITED){ //for exit will do later maybe we need to waitpid, or maybe i could use my sigchild handler? 

    }
    else{
        //send sigchild all cases
        sigchild_handler(sig);
    }
}
