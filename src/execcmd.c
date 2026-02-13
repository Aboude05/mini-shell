#include "execcmd.h"

// void quit_handler(){

// }
void quit(){
    pid_t pid = getpid();
    Kill(pid,SIGQUIT);
    //Signal(SIGQUIT, quit_handler);
}   


void commadansimple(char ***seq,int index_seq){
    char *commands[] = {"ls", "cat", "grep", NULL};
    bool exists = false;
    char **cmd = seq[index_seq];
    for (int i = 0; commands[i]!= NULL; i++){
        if (strcmp(commands[i], cmd[0]) == 0){
            exists = true;
            break;
        }
    }
    if (exists){
        pid_t pid = Fork();
        if (pid == 0){
        execvp(cmd[0],cmd);
        perror("exec failed");
        exit(EXIT_FAILURE);
        }

    }
}




// int execution(struct cmdline *l){  
//     char ***seq = l->seq;
//     char *tableau; // cat - ls - 
//     if (strcmp(cmd[0],"quit") == 0){
// 					quit();
// 			}
//     //pipe
//     for (i=0; l->seq[i]!=0; i++) {
//         //fork
//         //pipe
// 			char **cmd = l->seq[i];
// 			if (strcmp(cmd[i],"cat") == 0){
// 					cat();
// 			}
//             if (strcmp(cmd[i],"ls") == 0){
// 					ls();
// 			}
//             if (strcmp(cmd[i],"grep") == 0){
// 					grep();
// 			}

// 			printf("\n");
// 		}
//     return 0;
// 	}
