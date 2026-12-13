#include <stdio.h>
#include <unistd.h>
#include "dummy_main.h"

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("SLOW Fibonacci starting (PID: %d)\n", getpid());
    
    unsigned long long a = 0, b = 1, c;
    
    // Much larger Fibonacci with CPU work
    for (int i = 1; i <= 150; i++) {
        c = a + b;
        printf("Fib %d: %llu\n", i, c);
        a = b;
        b = c;
        
        // CPU-intensive work to make it slower
        for (int j = 0; j < 500000; j++) {
            volatile long long temp = 1LL * j * j;
            (void)temp;
        }
    }
    
    printf("SLOW Fibonacci finished (PID: %d)\n", getpid());
    return 0;
}
