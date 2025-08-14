#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

const char *PROMPT = "ksh> ";
const char DELIMITERS[] = " \t\n";

static char *trim_whitespace(char *str) {
  if (!str)
    return NULL;

  // Trim leading whitespace
  while (isspace((unsigned char)*str))
    str++;

  // If string is all whitespace
  if (*str == 0) {
    char *result = strdup("");
    return result;
  }

  // Trim trailing whitespace
  char *end = str + strlen(str) - 1;
  while (end > str && isspace((unsigned char)*end))
    end--;
  end[1] = '\0';

  return strdup(str);
}

static char *read_cmd(void) {
  char *cmd = NULL;
  size_t cmd_len = 0;

  printf("%s", PROMPT);
  fflush(stdout);

  int bytes_read = getline(&cmd, &cmd_len, stdin);
  if (bytes_read == -1) {
    free(cmd);
    return NULL;
  }

  if (bytes_read > 0 && cmd[bytes_read - 1] == '\n') {
    cmd[bytes_read - 1] = '\0';
  }

  char *trimmed = trim_whitespace(cmd);
  free(cmd); // Free the original
  return trimmed;
}

char **parse_cmd(char *cmd) {
  char **argv = malloc(64 * sizeof(char *));
  if (!argv)
    return NULL; // Check allocation

  char *cmd_copy = strdup(cmd); // Make a copy for strtok
  if (!cmd_copy) {
    free(argv);
    return NULL;
  }

  int argc = 0;
  char *token = strtok(cmd_copy, DELIMITERS);

  while (token != NULL && argc < 63) {
    argv[argc] = strdup(token);
    if (!argv[argc]) { // Check strdup success
      // Clean up and return NULL
      for (int i = 0; i < argc; i++)
        free(argv[i]);
      free(argv);
      free(cmd_copy);
      return NULL;
    }
    argc++;
    token = strtok(NULL, DELIMITERS);
  }
  argv[argc] = NULL;
  free(cmd_copy);
  return argv;
}

void free_argv(char **argv) {
  if (argv == NULL) {
    return;
  }
  for (int i = 0; argv[i] != NULL; i++) {
    free(argv[i]);
  }
  free(argv);
}

int execute_cmd(char **argv) {
  if (!argv || !argv[0])
    return -1;

  int child_pid = fork();

  if (child_pid == -1) {
    perror("fork failed");
    return -1;
  }

  if (child_pid == 0) {
    if (execvp(argv[0], argv) == -1) {
      perror(argv[0]); // More specific error message
      exit(EXIT_FAILURE);
    }
  }

  int status;
  if (waitpid(child_pid, &status, 0) == -1) {
    perror("waitpid failed");
    return -1;
  }
  return WEXITSTATUS(status);
}

void handle_sigint(int sig) {
  fflush(stdout);
  printf(" Press ctrl+D to exit. \n");
  printf("\n%s", PROMPT);
  fflush(stdout);
  // exit(0);
}

int main() {
  signal(SIGINT, handle_sigint);
  printf("Ksh - Type 'exit' to quit\n");

  while (1) {
    char *cmd = read_cmd();

    if (!cmd || strcmp(cmd, "exit") == 0 || strcmp(cmd, "exit()") == 0) {
      free(cmd); // Free before exit
      printf("Gooodbyte\n");
      break;
    }

    char **args = parse_cmd(cmd);
    if (args && args[0]) {
      execute_cmd(args);
    }

    free_argv(args);
    free(cmd);
  }
  return 0;
}
