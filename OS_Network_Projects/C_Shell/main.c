#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_CMD_LEN 1024
#define MAX_ARGS 64

// Function to display errors
void print_error(char *msg) {
    perror(msg);
}

// Handles I/O redirection (>, >>, <)
// Modifies argv by NULL-terminating it before the redirection symbols
void handle_redirection(char **argv) {
    int i = 0;
    int fd;

    while (argv[i] != NULL) {
        int redirect_found = 0;

        // Case: Output Overwrite (>)
        if (strcmp(argv[i], ">") == 0) {
            if (argv[i+1] == NULL) {
                fprintf(stderr, "Error: Missing output file.\n");
                exit(EXIT_FAILURE);
            }
            // Open file: Write Only, Create, Truncate
            fd = open(argv[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { print_error("open >"); exit(EXIT_FAILURE); }

            dup2(fd, STDOUT_FILENO); // Replace STDOUT
            close(fd);
            redirect_found = 1;
        }
            // Case: Output Append (>>)
        else if (strcmp(argv[i], ">>") == 0) {
            if (argv[i+1] == NULL) {
                fprintf(stderr, "Error: Missing output file.\n");
                exit(EXIT_FAILURE);
            }
            // Open file: Write Only, Create, Append
            fd = open(argv[i+1], O_WRONLY | O_CREAT | O_APPEND, 0644);
            if (fd < 0) { print_error("open >>"); exit(EXIT_FAILURE); }

            dup2(fd, STDOUT_FILENO); // Replace STDOUT
            close(fd);
            redirect_found = 1;
        }
            // Case: Input Redirection (<)
        else if (strcmp(argv[i], "<") == 0) {
            if (argv[i+1] == NULL) {
                fprintf(stderr, "Error: Missing input file.\n");
                exit(EXIT_FAILURE);
            }
            // Open file: Read Only
            fd = open(argv[i+1], O_RDONLY);
            if (fd < 0) { print_error("open <"); exit(EXIT_FAILURE); }

            dup2(fd, STDIN_FILENO); // Replace STDIN
            close(fd);
            redirect_found = 1;
        }

        // If redirection was found, terminate the argv list here
        if (redirect_found) {
            argv[i] = NULL;
            // Note: This implementation assumes redirection occurs at the end of the command.
            // Complex commands (e.g., ls > out.txt -l) would require argument shifting.
        }
        i++;
    }
}

// Execute a simple command (no pipe, but supports redirection)
void execute_simple_command(char *cmd) {
    char *argv[MAX_ARGS];
    int argc = 0;

    // Tokenize command string (split by whitespace)
    char *token = strtok(cmd, " \t\n");
    while (token != NULL && argc < MAX_ARGS - 1) {
        argv[argc++] = token;
        token = strtok(NULL, " \t\n");
    }
    argv[argc] = NULL; // The last element must be NULL for execvp

    if (argv[0] == NULL) return; // Empty command

    // Check for exit command
    if (strcmp(argv[0], "exit") == 0) {
        printf("Exiting shell...\n");
        exit(0);
    }

    pid_t pid = fork();

    if (pid < 0) {
        print_error("fork failed");
    } else if (pid == 0) {
        // Child Process
        handle_redirection(argv); // Handle redirection logic

        // Execute command
        if (execvp(argv[0], argv) < 0) {
            print_error("exec failed");
            exit(EXIT_FAILURE);
        }
    } else {
        // Parent Process
        waitpid(pid, NULL, 0); // Wait for child to finish
    }
}

// Execute command with Pipe (|)
void execute_piped_command(char *cmd) {
    // Split the command at the pipe symbol '|'
    char *left_cmd = strtok(cmd, "|");
    char *right_cmd = strtok(NULL, "|");

    if (left_cmd == NULL || right_cmd == NULL) {
        printf("Invalid pipe command.\n");
        return;
    }

    int pipefd[2]; // pipefd[0] = read, pipefd[1] = write
    if (pipe(pipefd) == -1) {
        print_error("pipe failed");
        return;
    }

    pid_t pid1 = fork();
    if (pid1 < 0) {
        print_error("fork 1 failed");
        return;
    }

    if (pid1 == 0) {
        // --- Child 1 (Left Command) ---
        // Close read end, not needed
        close(pipefd[0]);
        // Connect STDOUT to the write end of the pipe
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);

        // Parse arguments and execute
        char *argv[MAX_ARGS];
        int argc = 0;
        char *token = strtok(left_cmd, " \t\n");
        while (token != NULL) { argv[argc++] = token; token = strtok(NULL, " \t\n"); }
        argv[argc] = NULL;

        handle_redirection(argv); // Check for redirection (e.g., < in.txt)
        if (execvp(argv[0], argv) < 0) {
            print_error("exec child 1 failed");
            exit(EXIT_FAILURE);
        }
    }

    pid_t pid2 = fork();
    if (pid2 < 0) {
        print_error("fork 2 failed");
        return;
    }

    if (pid2 == 0) {
        // --- Child 2 (Right Command) ---
        // Close write end, not needed
        close(pipefd[1]);
        // Connect STDIN to the read end of the pipe
        dup2(pipefd[0], STDIN_FILENO);
        close(pipefd[0]);

        // Parse arguments and execute
        char *argv[MAX_ARGS];
        int argc = 0;
        char *token = strtok(right_cmd, " \t\n");
        while (token != NULL) { argv[argc++] = token; token = strtok(NULL, " \t\n"); }
        argv[argc] = NULL;

        handle_redirection(argv); // Check for redirection (e.g., > out.txt)
        if (execvp(argv[0], argv) < 0) {
            print_error("exec child 2 failed");
            exit(EXIT_FAILURE);
        }
    }

    // --- Parent Process ---
    // Parent must close BOTH ends of the pipe,
    // otherwise children might hang waiting for input/output.
    close(pipefd[0]);
    close(pipefd[1]);

    // Wait for both children to terminate
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
}

int main() {
    char input[MAX_CMD_LEN];

    while (1) {
        // a) Display prompt
        printf("my_shell$ ");
        fflush(stdout);

        // b) Read command
        if (fgets(input, MAX_CMD_LEN, stdin) == NULL) {
            break; // Break on EOF (Ctrl+D)
        }

        // Remove trailing newline character
        input[strcspn(input, "\n")] = 0;

        // Ignore empty input
        if (strlen(input) == 0) continue;

        // Check if pipe exists
        if (strchr(input, '|') != NULL) {
            execute_piped_command(input);
        } else {
            // Note: strtok modifies the string, but since we process
            // simple commands directly, copying isn't strictly necessary unless "exit" logic changes.
            execute_simple_command(input);
        }
    }

    return 0;
}