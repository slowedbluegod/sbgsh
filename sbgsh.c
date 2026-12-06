#include <sys/wait.h> // Macros and waitpid()
#include <unistd.h> // Process funcitons like fork(), exec()
#include <stdio.h> // Basic I/O header
#include <stdlib.h> // Useful header with functions, that work with strings
#include <string.h> // For strcmp() and strtok()
#include <unistd.h> // For getcwd()

/*
  Function declarations for built-in shell commands
*/

int sbgsh_cd(char **args);
int sbgsh_help(char **args);
int sbgsh_exit(char **args);

/*
  List of built-in commands, followed by their functions
*/

char *builtin_str[] = {
  "cd",
  "help",
  "exit",
};

int (*builtin_func[]) (char**) = {
  &sbgsh_cd,
  &sbgsh_help,
  &sbgsh_exit,
};

int sbgsh_num_builtins() {
  return sizeof(builtin_str) / sizeof(char *);
};

/*
  Built-in function implementations
*/

int sbgsh_cd(char **args) {
  if (args[1] == NULL) {
    fprintf(stderr, "sbgsh: expected argument to \"cd\"\n");
  }
  else {
    if (chdir(args[1]) != 0) {
      perror("sbgsh");
    }
  }
  return 1;
}

int sbgsh_help(char **args) {
  printf("---------------------------------------------\n");
  printf("-            slowedbluegod's sbgsh          -\n");
  printf("---------------------------------------------\n");

  printf("Type program names, arguments (if needed) and hit Enter.\n");
  printf("The following functions are built in:\n");

  for (int i = 0; i < sbgsh_num_builtins(); i++) {
    printf(" %s\n", builtin_str[i]);
  }

  printf("Use the 'man' command for informations on other functions.\n");
  printf("\n");
  printf("This shell is currently in beta, because I'm a rookie in system programming :P\n");
  printf("Thanks for Stephen Brennan, I am relying on his 2015 tutorial 'Write a Shell in C'\n");
  printf("\n");
}

int sbgsh_exit(char **args) {
  return 0;
}

// ------------------------------------------------------------------------------------

int sbgsh_launch(char **args) {
  pid_t pid, wpid;
  int status;

  pid = fork(); // Starting a child process;
  if (pid == 0) {
    if (execvp(args[0], args) == -1) {
      perror("sbgsh");
    }
    exit(EXIT_FAILURE);
  }
  else if (pid < 0) {
    // Failed to fork the process
    perror("sbgsh");
  }
  else {
    do {
      wpid = waitpid(pid, &status, WUNTRACED); // Waiting for process to change state
    } while (!WIFEXITED(status) && !WIFSIGNALED(status));
  }
  return 1;
}

int sbgsh_execute(char **args) {
  if (args[0] == NULL) {
    // Input is empty
    return 1;
  }
  
  for (int i = 0; i < sbgsh_num_builtins(); i++) {
    if (strcmp(args[0], builtin_str[i]) == 0) {
      return (*builtin_func[i])(args);
    }
  }
  return sbgsh_launch(args);
}

// ------------------------------------------------------------------------------------

// Using getline() instead of old-style method with manual buffering and malloc
char *sbgsh_read_line(void) {
  char *line = NULL;
  // We are using ssize_t instead of size_t because ssize_t can accept negative values
  ssize_t bufsize = 0; // getline() will allocate a buffer
  
  if (getline(&line, &bufsize, stdin) == -1) { // Checking if we've reached EOF
    if (feof(stdin)) {
      exit(EXIT_SUCCESS);
    }
    else {
      perror("readline"); // If we've not, call the readline error
      exit(EXIT_FAILURE);
    }
  }
  return line;
}

#define sbgsh_tok_bufsize 64 // Initializing a buffer for the input line
#define sbgsh_tok_delim " \t\r\n\a" // Initializing common delimiters for the input line
char **sbgsh_split_line(char *line) {
  int bufsize = sbgsh_tok_bufsize, pos = 0; // Creating an iterator for tokens
  char **tokens = malloc(bufsize * sizeof(char*)); // Allocating a block of memory for tokens
  char *token; // Variable for a current token

  if (!tokens) { // Exit failure
    fprintf(stderr, "sbgsh: allocation error\n");
    exit(EXIT_FAILURE);
  }

  token = strtok(line, sbgsh_tok_delim); // Splitting the input by delimiters
  while (token != NULL) {
    tokens[pos] = token;
    pos++;

    if (pos >= bufsize) { // Checking whether the input line is bigger than initialized buffer
      bufsize += sbgsh_tok_bufsize; // Making our buffer bigger
      tokens = realloc(tokens, bufsize * sizeof(char*)); // Reallocating new memory to tokens
      if (!tokens) {
        fprintf(stderr, "sbgsh: allocation error\n");
        exit(EXIT_FAILURE);
      }
    }
    token = strtok(NULL, sbgsh_tok_delim);
  }
  tokens[pos] = NULL;
  return tokens;
}

char *getcurdir(void) {
  char *cwd = malloc(256);

  if (getcwd(cwd, 256) == NULL) {
    perror("getcwd() error");
    free(256);
  }
  else {
    return cwd;
  }
}
// ------------------------------------------------------------------------------------

void sbgsh_loop(void) {
  char *line; // Input string
  char **args; // Arguments string
  int status; // Status of the shell
  
  do {
    printf("%s", getcurdir());
    printf(" - > ");

    // A couple of functions:
    // bgsh_read_line - reads input from user
    // bgsh_split_line - splits line into command and arguments
    // bgsh_exec - Checks when to exit
    line = sbgsh_read_line();
    args = sbgsh_split_line(line);
    status = sbgsh_execute(args);
    
    free(line);
    free(args);
  } while (status);
}

int main(int argc, char **argv) {
  // Some configs maybe
  // ...

  // Looping the shell
  sbgsh_loop();

  return EXIT_SUCCESS;
}
