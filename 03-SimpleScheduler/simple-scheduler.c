#define _GNU_SOURCE
#include "scheduler.h"
#include <fcntl.h>
#include <inttypes.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define NONE SIZE_MAX

typedef struct {
    pid_t pid;
    char *name;
    uint64_t arrival, completion, waiting, slices;
    size_t next;
    int status;
    bool done;
} Job;

typedef struct { size_t head, tail; } Queue;

static Job *jobs;
static size_t count, capacity;
static uint64_t tick;
static Queue ready = {NONE, NONE};
static volatile sig_atomic_t interrupted;
static bool input_closed;
static JobRequest pending;
static size_t received;

static void interrupt_scheduler(int sig) {
    (void)sig;
    interrupted = 1;
}

static void cleanup(bool emergency) {
    if (emergency) {
        for (size_t i = 0; i < count; i++)
            if (!jobs[i].done && jobs[i].pid > 0) kill(jobs[i].pid, SIGKILL);
        for (size_t i = 0; i < count; i++)
            if (!jobs[i].done && jobs[i].pid > 0)
                while (waitpid(jobs[i].pid, NULL, 0) < 0 && errno == EINTR) {}
    }
    for (size_t i = 0; i < count; i++) free(jobs[i].name);
    free(jobs);
}

static void fail(const char *message) {
    perror(message);
    cleanup(true);
    exit(EXIT_FAILURE);
}

static void enqueue(Queue *q, size_t i) {
    jobs[i].next = NONE;
    if (q->tail == NONE) q->head = i;
    else jobs[q->tail].next = i;
    q->tail = i;
}

static size_t dequeue(Queue *q) {
    size_t i = q->head;
    if (i == NONE) return NONE;
    q->head = jobs[i].next;
    if (q->head == NONE) q->tail = NONE;
    jobs[i].next = NONE;
    return i;
}

static void complete(size_t i, int status) {
    Job *job = &jobs[i];
    job->done = true;
    job->status = status;
    job->completion = tick > job->arrival ? tick - job->arrival : 1;
    printf("Completed: %s (PID %ld)\n", job->name, (long)job->pid);
}

static void signal_job(pid_t pid, int sig) {
    if (kill(pid, sig) == -1 && errno != ESRCH) fail("kill");
}

static int wait_job(pid_t pid) {
    int status;
    pid_t r;
    do { r = waitpid(pid, &status, WUNTRACED); } while (r == -1 && errno == EINTR);
    if (r == -1) fail("waitpid");
    return status;
}

static void add_job(const char *path, int fd) {
    if (count == capacity) {
        if (capacity > SIZE_MAX / sizeof(*jobs) / 2) {
            errno = ENOMEM;
            fail("Job table");
        }
        size_t new_capacity = capacity ? capacity * 2 : 16;
        Job *new_jobs = realloc(jobs, new_capacity * sizeof(*jobs));
        if (!new_jobs) fail("realloc");
        jobs = new_jobs;
        capacity = new_capacity;
    }
    char *name = strdup(path);
    if (!name) fail("strdup");
    size_t i = count++;
    jobs[i] = (Job){.name = name, .arrival = tick, .next = NONE};
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork job");
        jobs[i].done = true;
        jobs[i].status = -1;
        return;
    }
    if (pid == 0) {
        close(fd);
        struct sigaction sa = {0};
        sa.sa_handler = SIG_DFL;
        sigemptyset(&sa.sa_mask);
        if (sigaction(SIGINT, &sa, NULL) || sigaction(SIGTERM, &sa, NULL) || sigaction(SIGPIPE, &sa, NULL)) _exit(126);
        if (raise(SIGSTOP) != 0) _exit(126);
        int nullfd = open("/dev/null", O_RDONLY);
        if (nullfd == -1 || dup2(nullfd, STDIN_FILENO) == -1) _exit(126);
        if (nullfd != STDIN_FILENO) close(nullfd);
        execl(path, path, (char *)NULL);
        perror(path);
        _exit(127);
    }
    jobs[i].pid = pid;
    int status = wait_job(pid);
    if (WIFSTOPPED(status)) {
        enqueue(&ready, i);
        printf("Submitted: %s (PID %ld)\n", path, (long)pid);
    } else complete(i, status);
}

static void receive_jobs(int fd) {
    while (!input_closed && !interrupted) {
        ssize_t n = read(fd, (char *)&pending + received, sizeof(pending) - received);
        if (n == 0) {
            if (received) {
                errno = EPROTO;
                fail("Incomplete job request");
            }
            input_closed = true;
            break;
        }
        if (n < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            fail("read");
        }
        received += (size_t)n;
        if (received == sizeof(pending)) {
            if (!pending.path[0] || !memchr(pending.path, '\0', sizeof(pending.path))) {
                errno = EPROTO;
                fail("Invalid job request");
            }
            add_job(pending.path, fd);
            received = 0;
        }
    }
}

static void wait_for_input(int fd) {
    struct pollfd p = {.fd = fd, .events = POLLIN};
    sigset_t block, previous;
    sigemptyset(&block);
    sigaddset(&block, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &block, &previous) == -1) fail("sigprocmask");
    int r = interrupted ? 0 : ppoll(&p, 1, NULL, &previous);
    int saved_errno = errno;
    if (sigprocmask(SIG_SETMASK, &previous, NULL) == -1) fail("sigprocmask");
    errno = saved_errno;
    if (r < 0 && errno != EINTR) fail("ppoll");
    if (r > 0 && (p.revents & (POLLERR | POLLNVAL))) {
        errno = EIO;
        fail("poll pipe");
    }
}

static void wait_quantum(int tslice) {
    struct timespec deadline;
    if (clock_gettime(CLOCK_MONOTONIC, &deadline) == -1) fail("clock_gettime");
    deadline.tv_sec += tslice / 1000;
    deadline.tv_nsec += (long)(tslice % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }
    int r;
    do { r = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &deadline, NULL); }
    while (r == EINTR && !interrupted);
    if (r && r != EINTR) {
        errno = r;
        fail("clock_nanosleep");
    }
}

static void round_robin_schedule(int ncpu, int tslice, int fd) {
    Queue running = {NONE, NONE};
    Queue paused = {NONE, NONE};
    for (int n = 0; n < ncpu && ready.head != NONE; n++) {
        size_t i = dequeue(&ready);
        enqueue(&running, i);
        jobs[i].slices++;
        signal_job(jobs[i].pid, SIGCONT);
    }
    for (size_t i = ready.head; i != NONE; i = jobs[i].next) jobs[i].waiting++;
    if (!interrupted) wait_quantum(tslice);
    for (size_t i = running.head; i != NONE; i = jobs[i].next) signal_job(jobs[i].pid, SIGSTOP);
    tick++;
    while (running.head != NONE) {
        size_t i = dequeue(&running);
        int status = wait_job(jobs[i].pid);
        if (WIFSTOPPED(status)) enqueue(&paused, i);
        else complete(i, status);
    }
    receive_jobs(fd);
    while (paused.head != NONE) enqueue(&ready, dequeue(&paused));
}

static void print_report(void) {
    puts("\nScheduler report (times in TSLICE units):");
    printf("%-24s %8s %12s %10s %10s %s\n", "Command", "PID", "Completion", "Wait", "Run", "Status");
    for (size_t i = 0; i < count; i++) {
        Job *j = &jobs[i];
        char status[32];
        if (j->status == -1) strcpy(status, "fork failed");
        else if (WIFEXITED(j->status)) snprintf(status, sizeof(status), "exit %d", WEXITSTATUS(j->status));
        else if (WIFSIGNALED(j->status)) snprintf(status, sizeof(status), "signal %d", WTERMSIG(j->status));
        else strcpy(status, "unknown");
        printf("%-24s %8ld %12" PRIu64 " %10" PRIu64 " %10" PRIu64 " %s\n", j->name, (long)j->pid, j->completion, j->waiting, j->slices, status);
    }
    printf("Total jobs: %zu\n", count);
}

int main(int argc, char **argv) {
    int ncpu, tslice, fd;
    if (argc != 4 || parse_int(argv[1], 1, &ncpu) || parse_int(argv[2], 1, &tslice) || parse_int(argv[3], 0, &fd)) {
        fprintf(stderr, "Start the scheduler using ./simpleshell NCPU TSLICE_ms\n");
        return 1;
    }
    struct sigaction sa = {0};
    sa.sa_handler = interrupt_scheduler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGTERM, &sa, NULL) == -1) fail("sigaction");
    sa.sa_handler = SIG_IGN;
    if (sigaction(SIGINT, &sa, NULL) == -1) fail("sigaction");
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) fail("fcntl");
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("Scheduler PID: %ld\n", (long)getpid());
    while (!interrupted) {
        receive_jobs(fd);
        if (interrupted) break;
        if (ready.head != NONE) round_robin_schedule(ncpu, tslice, fd);
        else if (input_closed) break;
        else wait_for_input(fd);
    }
    close(fd);
    if (!interrupted) print_report();
    cleanup(interrupted != 0);
    return interrupted ? 1 : 0;
}
