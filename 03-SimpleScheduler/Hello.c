#include <stdio.h>
#include <unistd.h>
#include "dummy_main.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("QUICK Hello starting (PID: %d)\n", getpid());
    
    // Quick workload
    for (int i = 1; i <= 50; i++) {
        printf("Hello %d\n", i);
        
        // Minimal CPU work
        for (int j = 0; j < 50000; j++) {
            volatile long long temp = 1LL * j * j;
            (void)temp;
        }
    }
    
    printf("QUICK Hello finished (PID: %d)\n", getpid());
    return 0;
}
