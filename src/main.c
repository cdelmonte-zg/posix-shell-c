#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[]) {
  while (1) {

    // Flush after every printf
    setbuf(stdout, NULL);
    printf("$ ");

    char command[1024];
    fgets(command, sizeof(command), stdin);
    command[strcspn(command, "\n")] = 0;
    
    if (strcmp(command, "exit") == 0) {
      break;
    } 

    char *command_copy = strdup(command);

    char *token = strtok(command, " ");
    if (token != NULL) {
      if (strcmp(token, "echo") == 0) {
        char *arg = strtok(NULL, " ");
        if (arg != NULL) {
          printf("%s", arg);

          while ((arg = strtok(NULL, " ")) != NULL) {
            printf(" %s", arg);
          }
          printf("\n");
        } else {
          printf("\n");
        }
        continue;
      } else if (strcmp(token, "type") == 0) {
        char *arg = strtok(NULL, " ");
        if (arg != NULL) {
          if (strcmp(arg, "echo") == 0 || strcmp(arg, "type") == 0 || strcmp(arg, "exit") == 0) {
            printf("%s is a shell builtin\n", arg);
          } else {
            char *path = getenv("PATH");
            if (path != NULL) {
              char *path_copy = strdup(path);

              char *dir = strtok(path_copy, ":");
              int found = 0;

              while (dir != NULL) {
                char fullpath[1024];
                snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, arg);
                if (access(fullpath, X_OK) == 0) {
                  printf("%s is %s\n", arg, fullpath);
                  found = 1;
                  break;
                }
                dir = strtok(NULL, ":");
              }
              free(path_copy);
              if (found == 0)  {
                printf("%s: not found\n", arg);
              }
            } else {
              printf("%s: not found\n", arg);
            }
          }
        } else {
          printf("type: missing argument\n");
        }
        continue;
      } else {
        char *path = getenv("PATH");
        if (path != NULL) {
          char *path_copy = strdup(path);

          char *dir = strtok(path_copy, ":");
          int found_executable = 0;

          while (dir != NULL && !found_executable) {
            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, token);
            if (access(fullpath, X_OK) == 0) {
              
              int count = 0;
              char *tmp = command_copy;
              while (*tmp) {
                if (*tmp == ' ') {
                  count++;
                } 
                tmp++;
              }
              char *argv[count + 2];
              
              char *arg_copy = strdup(command_copy);
              char *arg = strtok(arg_copy, " ");

              int arg_index = 0;
              while (arg != NULL) {
                argv[arg_index++] = arg;
                arg = strtok(NULL, " ");
              }
              argv[arg_index] = NULL;
              
              pid_t pid = fork();
              if (pid < 0) {
                perror("fork failed");
                free(arg_copy);
                free(path_copy);
                free(command_copy);
                exit(EXIT_FAILURE);
              } else if (pid == 0) {
                execvp(fullpath, argv);
                exit(1);
              } else {
                int status;
                waitpid(pid, &status, 0);
              }
              free(arg_copy);
              found_executable = 1;
            }
            dir = strtok(NULL, ":");
          }
          free(path_copy);
          if (found_executable) {
            free(command_copy);
            continue;
          }
        }
      }
    }
    
    free(command_copy);
    printf("%s: command not found\n", command);
  }

  return 0;
}
