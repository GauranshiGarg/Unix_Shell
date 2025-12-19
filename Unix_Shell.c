#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>

#define MAX_LINE 1024
#define MAX_ARGS 128


//yaha pr I will handle the signals for copy paste
void sigint_handler(int sig){
    write(1,"\nmyshell> ", 10);
}

//yaha pr I will parse the command line instructions to arguements
int parse(char *line, char **args){
    int i=0;
    args[i]=strtok(line, " \t\n");
    while(args[1]!= NULL){
        i++;
        args[i]=strtok(NULL, " \t\n");
    }
    return i;
}

//this is handling the input and output 
void handle_redirection(char **args){
    for (int i=0;args[i]!=NULL; i++){
        if (strcmp(args[i], ">") == 0) {
            int fd = open(args[i+1], O_WRONLY | O_CREAT | O_TRUNC, 0644); //write only, create new and truncate previous file 
            dup2(fd, STDOUT_FILENO);
            close(fd);
            args[i] = NULL;
        }
        else if (strcmp(args[i], "<") == 0) {
            int fd = open(args[i+1], O_RDONLY);
            dup2(fd, STDIN_FILENO);
            close(fd);
            args[i] = NULL;
        }
    }
}

// executing the piped insts yaha pr
void execute_pipe(char **left, char **right) {
    int fd[2];
    pipe(fd);

    if (fork() == 0) {
        dup2(fd[1], STDOUT_FILENO);
        close(fd[0]);  //writing end
        execvp(left[0], left); 
        perror("exec");
        exit(1);
    }
    if (fork() == 0) {
        dup2(fd[0], STDIN_FILENO);
        close(fd[1]); //reading end
        execvp(right[0], right); 
        perror("exec");
        exit(1);
    }

    close(fd[0]);
    close(fd[1]);
    wait(NULL);
    wait(NULL);
}

int main() {
    char line[MAX_LINE];
    char *args[MAX_ARGS];

    signal(SIGINT, sigint_handler);

    while (1) {
        printf("myshell> ");
        fflush(stdout);

        if (!fgets(line, MAX_LINE, stdin))
            break;

        int argc = parse(line, args);
        if (argc == 0) continue;

        //built in commands 
        if (strcmp(args[0], "exit") == 0)
            break;

        if (strcmp(args[0], "cd") == 0) {
            if (args[1] != NULL)
                chdir(args[1]);
            continue;
        }
        
        //wtv works in bg
        int background = 0;
        if (strcmp(args[argc - 1], "&") == 0) {
            background = 1;
            args[argc - 1] = NULL;
        }

        //handing pipes and stuff
        for (int i = 0; i < argc; i++) {
            if (strcmp(args[i], "|") == 0) {
                args[i] = NULL;
                execute_pipe(args, &args[i + 1]);
                goto next;
            }
        }
        
        //normal exec
           pid_t pid = fork();

        if (pid == 0) {
            handle_redirection(args);
            execvp(args[0], args);
            perror("exec");
            exit(1);
        }
        else if (pid > 0) {
            if (!background)
                waitpid(pid, NULL, 0);
        }
        else {
            perror("fork");
        }

        next:;
    }
    return 0;
}
