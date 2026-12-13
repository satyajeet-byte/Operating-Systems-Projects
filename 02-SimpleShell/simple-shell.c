#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/resource.h>

typedef struct {
    char *command;
    time_t start_time;
    time_t end_time;
    double duration;
    pid_t *pids;
    size_t count;
    long memory_used;
    int status;
} command_details;

static command_details *history;
static size_t history_count;
static volatile sig_atomic_t interrupted;

static void ctrl_c(int sig) {
    (void)sig;
    interrupted = 1;
}

static void *checked_alloc(void *ptr, size_t size) {
    void *result = realloc(ptr, size);
    if (!result) {
        perror("realloc");
        exit(EXIT_FAILURE);
    }
    return result;
}

static char *copy_string(const char *s) {
    char *copy = strdup(s);
    if (!copy) {
        perror("strdup");
        exit(EXIT_FAILURE);
    }
    return copy;
}

static void show_history(int detailed) {
    if (!history_count) {
        puts("No command saved in history");
        return;
    }
    for (size_t i = 0; i < history_count; i++) {
        command_details *h = &history[i];
        if (!detailed) {
            puts(h->command);
            continue;
        }
        printf("\nCommand: %s\nNumber of processes: %zu\nProcess PID(s):", h->command, h->count);
        for (size_t j = 0; j < h->count; j++)
            printf(" %ld", (long)h->pids[j]);
        if (!h->count) printf(" N/A");
        printf("\nStart time: %s", ctime(&h->start_time));
        printf("End time: %s", ctime(&h->end_time));
        printf("Duration: %.6f sec\nPeak child RSS: %ld KB\nExit status: %d\n",
               h->duration, h->memory_used, h->status);
    }
}

static char **parse(char *command) {
    char **args = NULL;
    size_t count = 0;
    char *save;
    for (char *token = strtok_r(command, " \t\r\n", &save); token;
         token = strtok_r(NULL, " \t\r\n", &save)) {
        args = checked_alloc(args, (count + 2) * sizeof(*args));
        args[count++] = token;
    }
    args = checked_alloc(args, (count + 1) * sizeof(*args));
    args[count] = NULL;
    return args;
}

static void stop_children(const pid_t *pids, size_t first, size_t count) {
    for (size_t i = first; i < count; i++)
        kill(pids[i], SIGKILL);
}

static int execute(char ***commands, size_t count, command_details *h) {
    int previous = -1;
    int failed = 0;
    h->pids = checked_alloc(NULL, count * sizeof(*h->pids));
    for (size_t i = 0; i < count && !interrupted; i++) {
        int next[2] = {-1, -1};
        if (i + 1 < count && pipe(next) == -1) {
            perror("pipe");
            failed = 1;
            break;
        }
        pid_t pid = fork();
        if (pid == 0) {
            struct sigaction action = {0};
            action.sa_handler = SIG_DFL;
            sigemptyset(&action.sa_mask);
            if (sigaction(SIGINT, &action, NULL) == -1 ||
                (previous != -1 && dup2(previous, STDIN_FILENO) == -1) ||
                (next[1] != -1 && dup2(next[1], STDOUT_FILENO) == -1)) {
                perror("child setup");
                _exit(126);
            }
            if (previous != -1) close(previous);
            if (next[0] != -1) close(next[0]);
            if (next[1] != -1) close(next[1]);
            execvp(commands[i][0], commands[i]);
            int code = errno == ENOENT ? 127 : 126;
            perror(commands[i][0]);
            _exit(code);
        }
        if (previous != -1) close(previous);
        if (next[1] != -1) close(next[1]);
        previous = next[0];
        if (pid < 0) {
            perror("fork");
            failed = 1;
            break;
        }
        h->pids[h->count++] = pid;
    }
    if (previous != -1) close(previous);
    if (failed || interrupted) stop_children(h->pids, 0, h->count);
    int result = failed ? 1 : 0;
    for (size_t i = 0; i < h->count; i++) {
        int status;
        struct rusage usage;
        pid_t waited;
        do {
            if (interrupted) stop_children(h->pids, i, h->count);
            waited = wait4(h->pids[i], &status, 0, &usage);
        } while (waited == -1 && errno == EINTR);
        if (waited == -1) {
            perror("wait4");
            result = 1;
            continue;
        }
        if (usage.ru_maxrss > h->memory_used) h->memory_used = usage.ru_maxrss;
        if (i + 1 == count && !failed) {
            if (WIFEXITED(status)) result = WEXITSTATUS(status);
            else if (WIFSIGNALED(status)) result = 128 + WTERMSIG(status);
        }
    }
    return interrupted ? 130 : result;
}

static int launch(char *command, command_details *h) {
    if (strpbrk(command, "\\\"'<>")) {
        fprintf(stderr, "Quotes, backslashes and redirection are not supported\n");
        return 2;
    }
    char *copy = copy_string(command);
    char *rest = copy;
    char *part;
    char ***commands = NULL;
    size_t count = 0;
    int result = 0;
    while ((part = strsep(&rest, "|")) != NULL) {
        commands = checked_alloc(commands, (count + 1) * sizeof(*commands));
        commands[count++] = parse(part);
        if (!commands[count - 1][0]) {
            fprintf(stderr, "Invalid pipeline: empty command\n");
            result = 2;
            break;
        }
    }
    if (!result) {
        if (count == 1 && strcmp(commands[0][0], "history") == 0) {
            if (commands[0][1]) {
                fprintf(stderr, "Usage: history\n");
                result = 2;
            } else {
                show_history(0);
            }
        } else {
            result = execute(commands, count, h);
        }
    }
    for (size_t i = 0; i < count; i++) free(commands[i]);
    free(commands);
    free(copy);
    return result;
}

int main(void) {
    struct sigaction action = {0};
    action.sa_handler = ctrl_c;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }
    char *line = NULL;
    size_t capacity = 0;
    do {
        if (interrupted) break;
        printf("custom_shell:~$ ");
        fflush(stdout);
        ssize_t length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (!interrupted && ferror(stdin)) perror("getline");
            break;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (line[strspn(line, " \t")] == '\0') continue;
        command_details h = {0};
        h.command = copy_string(line);
        struct timespec start, end;
        h.start_time = time(NULL);
        clock_gettime(CLOCK_MONOTONIC, &start);
        h.status = launch(line, &h);
        clock_gettime(CLOCK_MONOTONIC, &end);
        h.end_time = time(NULL);
        h.duration = (double)(end.tv_sec - start.tv_sec) +
                     (end.tv_nsec - start.tv_nsec) / 1e9;
        history = checked_alloc(history, (history_count + 1) * sizeof(*history));
        history[history_count++] = h;
    } while (!interrupted);
    putchar('\n');
    show_history(1);
    for (size_t i = 0; i < history_count; i++) {
        free(history[i].command);
        free(history[i].pids);
    }
    free(history);
    free(line);
    return interrupted ? 130 : 0;
}
