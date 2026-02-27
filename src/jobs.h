#include "csapp.h"
#include "readcmd.h"
#ifndef JOBS_H
#define JOBS_H

#define MAXJOBS 10


typedef enum {
    JOB_UNUSED = 0,
    JOB_FOREGROUND,
    JOB_BACKGROUND,
    JOB_STOPPED,
    JOB_DONE
} job_status_t; // enumaration des états possibles

typedef struct {
    int id;                 
    pid_t pid;               
    job_status_t status;    
    struct cmdline *l;      
} job_t; //strcuture de job

typedef job_t job_tableau[MAXJOBS]; // tableau de job ayant 10 comme nombre de job max

extern job_tableau tableau_global;


int premier_case_libre(job_tableau tableau);

int numero_fg(job_tableau tableau);

void ajouter_job(job_tableau tableau, job_t job_a_ajouter);

void supprimer_job(job_tableau tableau, job_t job_a_supprimer);

void init_tableau(job_tableau tableau);

int generate_new_id(job_tableau tableau);

job_t* find_job_by_pid(job_tableau tableau, pid_t pid);

void afficher_jobs(job_tableau tableau);

void fg(char **cmd);

void bg(char **cmd);

void stop(char **cmd);

#endif