#include <ctype.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
const char *PROMPT = "ksh> ";
const char DELIMITERS[] = " \t\n";

enum Output {
  STDOUT,
  F,
};

struct ParsedArgs {
  char *arg0;
  char **argv;
  int argc;
  enum Output output;
  char *outputLoc;
};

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

int parse_cmd(struct ParsedArgs *args, char *cmd) {
  char **argv = malloc(64 * sizeof(char *));
  if (!argv)
    return -1; // Check allocation

  char *cmd_copy = strdup(cmd); // Make a copy for strtok
  if (!cmd_copy) {
    free(argv);
    return -1;
  }

  int argc = 0;
  char *token = strtok(cmd_copy, DELIMITERS);
  enum Output op = STDOUT;
  char *opLoc = NULL;
  while (token != NULL && argc < 63) {
    if (strcmp(token, ">") == 0) {
      op = F;
      // Need to parse the space after '>'
      token = strtok(NULL, DELIMITERS);
      opLoc = token;
      break;
    }

    argv[argc] = strdup(token);
    if (!argv[argc]) { // Check strdup success
      // Clean up and return NULL
      for (int i = 0; i < argc; i++)
        free(argv[i]);
      free(argv);
      free(cmd_copy);
      return -1;
    }
    argc++;
    token = strtok(NULL, DELIMITERS);
  }
  argv[argc] = NULL;
  free(cmd_copy);
  args->argv = argv;
  args->argc = argc;
  args->arg0 = argv[0];
  args->output = op;
  args->outputLoc = opLoc;
  return 1;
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

int execute_cmd(struct ParsedArgs *args) {
  if (args->output == F && args->outputLoc != NULL) {
    printf("Opening redirect: |%s|\n", args->outputLoc);

    int fd = open(args->outputLoc, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
      perror("open");
      exit(EXIT_FAILURE);
    }
    if (dup2(fd, STDOUT_FILENO) == -1) {
      perror("dup2");
      exit(EXIT_FAILURE);
    }
    close(fd);
  }

  if (!(*args).argv || !(*args).argv[0])
    return -1;

  if (strcmp((*args).argv[0], "cd") == 0) {
    if (!(*args).argv[1] || strcmp((*args).argv[1], "") == 0 ||
        strcmp((*args).argv[1], "~") == 0) {
      (*args).argv[1] = getenv("HOME");
    }
    return chdir((*args).argv[1]);
  }

  int child_pid = fork();

  if (child_pid == -1) {
    perror("fork failed");
    return -1;
  }

  if (child_pid == 0) {
    if (execvp((*args).argv[0], (*args).argv) == -1) {
      perror((*args).argv[0]); // More specific error message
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
    struct ParsedArgs args;
    parse_cmd(&args, cmd);
    if (args.argv && args.argv[0]) {
      execute_cmd(&args);
    }

    free(cmd);
  }
  return 0;
}
