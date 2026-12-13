#define _POSIX_C_SOURCE 200809L
#include "scheduler.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t stopping;

static void stop_shell(int sig) {
    (void)sig;
    stopping = 1;
    close(STDIN_FILENO);
}

static int set_handler(int sig, void (*handler)(int)) {
    struct sigaction sa = {0};
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    return sigaction(sig, &sa, NULL);
}

static int submit(const char *path, int fd) {
    struct stat st;
    if (strlen(path) >= JOB_PATH_SIZE) {
        fprintf(stderr, "Executable path is too long\n");
        return 0;
    }
    if (stat(path, &st) == -1 || access(path, X_OK) == -1) {
        perror(path);
        return 0;
    }
    if (!S_ISREG(st.st_mode)) {
        fprintf(stderr, "%s: not a regular file\n", path);
        return 0;
    }
    JobRequest request = {0};
    strcpy(request.path, path);
    size_t sent = 0;
    while (sent < sizeof(request)) {
        ssize_t n = write(fd, (char *)&request + sent, sizeof(request) - sent);
        if (n < 0 && errno == EINTR) {
            if (stopping && sent == 0) return 0;
            continue;
        }
        if (n <= 0) {
            perror("Sending job to scheduler");
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

static int shell_loop(int fd) {
    char *line = NULL;
    size_t capacity = 0;
    int result = 0;
    while (!stopping) {
        printf("SimpleShell$ ");
        fflush(stdout);
        ssize_t n = getline(&line, &capacity, stdin);
        if (n < 0 || stopping) {
            if (!stopping && ferror(stdin)) {
                perror("Reading input");
                result = 1;
            }
            break;
        }
        if (strpbrk(line, "|<>\\\"'&;")) {
            fprintf(stderr, "Pipes, redirection and shell operators are not supported\n");
            continue;
        }
        char *save;
        char *cmd = strtok_r(line, " \t\r\n", &save);
        if (!cmd) continue;
        char *arg = strtok_r(NULL, " \t\r\n", &save);
        if (!strcmp(cmd, "exit") && !arg) break;
        if (!strcmp(cmd, "schedule") && !arg) {
            puts("Scheduling starts automatically on submission.");
            continue;
        }
        if (strcmp(cmd, "submit") || !arg || strtok_r(NULL, " \t\r\n", &save)) {
            fprintf(stderr, "Usage: submit ./executable (or exit)\n");
            continue;
        }
        if (submit(arg, fd) < 0) {
            result = 1;
            break;
        }
    }
    free(line);
    return result;
}

int main(int argc, char **argv) {
    int ncpu, tslice;
    if (argc != 3 || parse_int(argv[1], 1, &ncpu) || parse_int(argv[2], 1, &tslice)) {
        fprintf(stderr, "Usage: %s NCPU TSLICE_ms (positive integers)\n", argv[0]);
        return 1;
    }
    int fd[2];
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }
    if (set_handler(SIGINT, stop_shell) || set_handler(SIGTERM, stop_shell) || set_handler(SIGPIPE, SIG_IGN)) {
        perror("sigaction");
        close(fd[0]);
        close(fd[1]);
        return 1;
    }
    pid_t scheduler = fork();
    if (scheduler == -1) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        return 1;
    }
    if (scheduler == 0) {
        close(fd[1]);
        if (setpgid(0, 0) == -1 || set_handler(SIGINT, SIG_IGN) || set_handler(SIGTERM, SIG_DFL)) {
            perror("Scheduler setup");
            _exit(1);
        }
        char read_fd[32];
        snprintf(read_fd, sizeof(read_fd), "%d", fd[0]);
        execl("./simple-scheduler", "simple-scheduler", argv[1], argv[2], read_fd, (char *)NULL);
        perror("Starting scheduler");
        _exit(1);
    }
    if (setpgid(scheduler, scheduler) == -1 && errno != EACCES && errno != ESRCH) {
        perror("setpgid");
    }
    close(fd[0]);
    printf("NCPU=%d, TSLICE=%d ms\n", ncpu, tslice);
    puts("Use submit ./executable; Ctrl+C or exit to finish.");
    int result = shell_loop(fd[1]);
    close(fd[1]);
    puts("\nWaiting for submitted jobs to finish...");
    fflush(stdout);
    int status;
    pid_t waited;
    do { waited = waitpid(scheduler, &status, 0); } while (waited == -1 && errno == EINTR);
    if (waited == -1) {
        perror("waitpid");
        return 1;
    }
    return result || !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}
