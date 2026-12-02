#include <stdio.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/*
Your program must take two command-line arguments. The first is the name of the
file (discussed below) containing the downloads to be processed. The second is
an integer indicating the maximum number of downloading processes that may be
executing at one time (this is so that the user can control the load from this
program)
*/

int main(int argc, char **argv) {
  // making sure we have enough arguments
  if (argc != 3) {
    printf("usage: %s <file_name> <int maxDownloadAmount>", argv[0]);
    exit(EXIT_FAILURE);
  }

  // atoi is unsafe, strtol instead
  char *endptr;
  long maxDownloadAmount = strtol(argv[2], &endptr, 10);

  if (*endptr != '\0' || maxDownloadAmount <= 0) {
    printf("invalid max download amount: %s\n", argv[2]);
    exit(EXIT_FAILURE);
  }

  // opens file
  FILE *fp = fopen(argv[1], "r");
  
  if(fp == NULL) 
  {
    perror("error with file");
    exit(EXIT_FAILURE);
  }

  char outfile[256];
  char url[256];
  char timeout[16];

  int running = 0;

  char *line = NULL;
  size_t cap = 0;
  int lineNumber = 0;

  // get each line
  while (getline(&line, &cap, fp) != -1) {
    lineNumber++;
    int fields = sscanf(line, "%255s %255s %15s", outfile, url, timeout);
    if (fields < 2)
      continue;

    if (running >= maxDownloadAmount) {
      wait(NULL);
      running--;
    }

    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      break;
    }
    if (pid == 0) {
      // child: becomes curl
      if (fields != 3) {
        execlp("curl", "curl", "-o", outfile, "-s", url, (char *)NULL);
      } else {
        execlp("curl", "curl", "-m", timeout, "-o", outfile, "-s", url,
               (char *)NULL);
      }
      perror("execlp"); // only runs if execlp failed
      exit(EXIT_FAILURE);
    } else {
      printf("process %d processing line #%d\n", (int)pid, lineNumber);
      running++; // parent
    }
  }

  // free get line and close fopen
  free(line);
  fclose(fp);

  for (int i = 0; i < running; i++) {
    wait(NULL);
  }

  return EXIT_SUCCESS;
}
