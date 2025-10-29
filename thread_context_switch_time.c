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
    pthread_t *threads;
    struct timespec *start_times;
    struct timespec *end_times;
    size_t count;
} Tasks;

static Tasks g_tasks = {};

Tasks tasks_make(size_t count)
{
    Tasks tasks = {
        .threads = malloc(count * sizeof(pthread_t)),
        .start_times = malloc(count * sizeof(struct timespec)),
        .end_times = malloc(count * sizeof(struct timespec)),
        .count = count,
    };

    assert(tasks.threads != NULL);
    assert(tasks.start_times != NULL);
    assert(tasks.end_times != NULL);

    return tasks;
}

void tasks_destroy(Tasks* tasks)
{
    free(tasks->threads);
    free(tasks->start_times);
    free(tasks->end_times);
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

void* task_function(void* arg)
{
    size_t index = (size_t)arg;
    if (clock_gettime(CLOCK_REALTIME, &g_tasks.end_times[index]) != 0) {
        panic("Couldn't get the end time after creating thread %ld", index);
    }
    printf("Executing task %ld\n", index);
}

void tasks_spawn_all(Tasks* tasks)
{
    for (size_t i = 0; i < tasks->count; i++) {
        if (clock_gettime(CLOCK_REALTIME, &tasks->start_times[i]) != 0) {
            panic("Couldn't get the start time before creating thread %ld", i);
        }
        int pthread_result = pthread_create(&tasks->threads[i], NULL, task_function, (void*)i);
        if (pthread_result != 0) {
            panic("Couldn't create pthread tasks->threads[%ld]", i);
        }
    }
}

void tasks_wait(Tasks const* tasks)
{
    assert(tasks == &g_tasks);

    double average_delta_t = 0;
    for (size_t i = 0; i < tasks->count; i++) {
        if (pthread_join(tasks->threads[i], NULL) != 0) {
            panic("pthread_join(tasks->threads[%ld]) failed", i);
        }
        double delta_t = clock_diff_ns(tasks->end_times[i], tasks->start_times[i]);
        printf("Δt[%ld] = %g ns\n", i, delta_t);
        average_delta_t += delta_t;
    }
    average_delta_t /= tasks->count;
    printf("Average Δt = %g ns\n", average_delta_t);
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
    g_tasks = tasks_make(task_count);
    tasks_spawn_all(&g_tasks);
    tasks_wait(&g_tasks);
    tasks_destroy(&g_tasks);
}
