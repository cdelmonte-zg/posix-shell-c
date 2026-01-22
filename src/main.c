#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/unistd.h>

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
      } 
    } 

    printf("%s: command not found\n", command);
  }

  return 0;
}
