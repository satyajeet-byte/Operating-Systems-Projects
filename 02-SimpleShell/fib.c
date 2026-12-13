#include <stdio.h>
#include <stdlib.h>

int fib(int n) {
  if(n<2) return n;
  else return fib(n-1)+fib(n-2);
}

int main(int argc, char *argv[]) {
    if(argc!=2){
        printf("Use : %s <n>\n",argv[0]);
        exit(1);
    }
    
    int n = atoi(argv[1]);

    if(n<0){
        printf("please provide a non-negative integer");
    }else{
        printf("%d\n", fib(n));
    }
    return 0;
}
