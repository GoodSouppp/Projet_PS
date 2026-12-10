#include <string.h>
#include "fonctions.h"


int main(){
    smp_t seg;
    char line[1024];
    int quitter = 0;
    while (!quitter) {
        fprintf(stdout, "\n");
        printf(">> ");
        fflush(stdout);
        
        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }
        if ( strcmp(line, "boot") ){
            init_smp(seg);
        }
    }

   
    exit(EXIT_SUCCESS);

}