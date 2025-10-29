#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define NS_PER_SECOND 1000000000
#define S_TO_NS (1e+9)
#define panic(fmt, ...) (fprintf(stderr, fmt"\n", ##__VA_ARGS__), exit(1))

void usage(const char** argv)
{
    fprintf(stderr, "Usage: %s <task_count>\n", argv[0]);
    fprintf(stderr, "    - task_count: The number of tasks to perform.\n");
    exit(1);
}

typedef struct {
    pid_t *pids;
    size_t count;
} Tasks;

Tasks tasks_make(size_t count)
{
    Tasks tasks = { 
        .pids = malloc(count * sizeof(pid_t)),
        .count = count
    };
    assert(tasks.pids != NULL);
    return tasks;
}

void tasks_destroy(Tasks* tasks)
{
    free(tasks->pids);
}

double clock_diff_ns(struct timespec t2, struct timespec t1)
{
    struct timespec diff = {
        .tv_nsec = t2.tv_nsec - t1.tv_nsec,
        .tv_sec  = t2.tv_sec - t1.tv_sec,
    };
    if (diff.tv_sec > 0 && diff.tv_nsec < 0) {
        diff.tv_nsec += NS_PER_SECOND;
        diff.tv_sec--;
    } else if (diff.tv_sec < 0 && diff.tv_nsec > 0) {
        diff.tv_nsec -= NS_PER_SECOND;
        diff.tv_sec++;
    }
    return S_TO_NS * diff.tv_sec + diff.tv_nsec;
}

double tasks_add_one(Tasks* tasks, size_t index)
{
    int fd[2];
    if (pipe(fd) != 0) {
        panic("Couldn't create the pipe at process %ld", index);
    }

    struct timespec start, end;

    if (clock_gettime(CLOCK_REALTIME, &start) != 0) {
        panic("Couldn't get the start time");
    }

    tasks->pids[index] = fork();
    if (tasks->pids[index] < 0) {
        panic("Couldn't fork() at process %ld", index);
    }
    if (tasks->pids[index] == 0) {
        // Child process.
        if (clock_gettime(CLOCK_REALTIME, &end) != 0) {
            panic("Couldn't get the end time");
        }
        double elapsed = clock_diff_ns(end, start);

        write(fd[1], &elapsed, sizeof(elapsed));
        close(fd[1]);
        close(fd[0]);
        printf("Executing task %ld\n", index);
        exit(0);
    } else {
        // Parent process.
        double result;
        read(fd[0], &result, sizeof(result));
        close(fd[0]);
        close(fd[1]);
        return result;
    }
    return 0.0; // unreachable
}

void tasks_wait(Tasks const* tasks)
{
    for (size_t i = 0; i < tasks->count; i++) {
        waitpid(tasks->pids[i], NULL, 0);
    }
}

int main(int argc, const char** argv)
{
    if (argc != 2) {
        usage(argv);
    }
    int task_count = atoi(argv[1]);
    if (task_count <= 0) {
        panic("The number of tasks must be a positive number.");
    }
    Tasks tasks = tasks_make(task_count);

    double average_delta_t = 0;
    for (size_t i = 0; i < tasks.count; i++) {
        double delta_t = tasks_add_one(&tasks, i);
        printf("Δt[%ld] = %g ns\n", i, delta_t);
        average_delta_t += delta_t;
    }
    average_delta_t /= tasks.count;
    printf("Average Δt = %g ns\n", average_delta_t);

    tasks_wait(&tasks);
    tasks_destroy(&tasks);
}
