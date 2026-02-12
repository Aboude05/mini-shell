#include "execcmd.h"

void quit(){

    pid_t pid = getpid();
    Kill(pid, SIGQUIT);

}



