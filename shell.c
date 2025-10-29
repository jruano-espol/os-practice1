#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define ASCII_COLOR_END  "\033[0m"
#define ASCII_COLOR_CYAN "\033[0;36m"

#define PROMPT_TEXT        "$"
#define PROMPT_START       ASCII_COLOR_CYAN PROMPT_TEXT ASCII_COLOR_END
#define PROMPT_BUFFER_SIZE (1 << 10)

#define STDIN  0
#define STDOUT 1
#define STDERR 2

void strip_newline(char* str, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        if (str[i] == '\n') {
            str[i] = '\0';
            return;
        }
    }
}

void command_run(const char* command)
{
    int fd[2];
    int pipe_result = pipe(fd);
    assert(pipe_result == 0);

    pid_t pid = fork();
    assert(pid >= 0);

    if (pid == 0) {
        close(STDOUT);
        int fd_out = dup(fd[1]);
        assert(fd_out == STDOUT);

        close(fd[0]);
        close(fd[1]);

        execl("/bin/sh", "proceso", "-c", command, NULL);
    } else {
        close(fd[1]);
        char output[1 << 8];
        ssize_t bytes_read = 0;
        while ((bytes_read = read(fd[0], output, sizeof(output))) > 0) {
            printf("%.*s", (int)bytes_read, output);
        }
        assert(bytes_read == 0);
        close(fd[0]);
    }
}

int main(void)
{
    while (true) {
        char prompt[PROMPT_BUFFER_SIZE];
        printf(PROMPT_START " ");
        if (fgets(prompt, sizeof(prompt), stdin) != NULL) {
            strip_newline(prompt, sizeof(prompt));
            if (strcmp(prompt, "exit") == 0) {
                break;
            } else {
                command_run(prompt);
                printf("\n");
            }
        }
    }
    return 0;
}
