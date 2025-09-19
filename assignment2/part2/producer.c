#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>
#include <signal.h>

// Global variables for signal handlers
volatile sig_atomic_t shutdown_flag = 0;
volatile sig_atomic_t stats_flag = 0;

void handle_sigint(int sig) {
	shutdown_flag = 1;
}

void handle_sigusr1 (int sig) {
	stats_flag = 1;
}

int main(int argc, char *argv[]) {
	struct sigaction sa;
	sa.sa_handler = handle_sigint;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, NULL);

	FILE *input = stdin;
	int buffer_size = 4096;
	int  opt;
	const char *text_file;
	int verbose = 0;
	while ((opt = getopt(argc, argv, "f:b:vh")) != -1){
		switch(opt) {
			case 'f':
				text_file = optarg;
				break;
			case 'b':
				buffer_size = atoi(optarg);
				break;
			case 'v':
				verbose = 1;
				break;
			case 'h':
			default:
				printf("Usage: %s [-f file] [-b size] [-v]\n", argv[0]);
				exit(1);
		}
	}
	if(text_file != NULL){
		input = fopen(text_file, "r");
		if (input == NULL) {
			printf("Error: Could not open input file\n");
		}
	}
	
	char *buffer = (char*)malloc(buffer_size);
	if (buffer == NULL) {
		fprintf(stderr, "Error: Failed to allocate memory!\n");
		return 1;
	}


	while (fgets(buffer, sizeof(buffer), input)) {
		printf("%s", buffer);
	}
	fclose(input);
	free(buffer);
	return 0;
}
