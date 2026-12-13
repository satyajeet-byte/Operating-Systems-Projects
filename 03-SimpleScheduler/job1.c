#include <stdio.h>
#include <unistd.h>
#include "dummy_main.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("MEDIUM Counter starting (PID: %d)\n", getpid());
    
    // Medium workload
    for (int i = 1; i <= 600; i++) {
        printf("Medium Count: %d\n", i);
        
        // Some CPU work
        for (int j = 0; j < 200000; j++) {
            volatile long long temp = 1LL * j * j;
            (void)temp;
        }
    }
    
    printf("MEDIUM Counter finished (PID: %d)\n", getpid());
    return 0;
}
