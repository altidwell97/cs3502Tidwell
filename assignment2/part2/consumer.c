#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>
#include <time.h>
#include <signal.h>

// Global variables for signal handlers
volatile sig_atomic_t shutdown_flag = 0;
volatile sig_atomic_t stats_flag = 0;

void handle_sigint(int sig) {
	shutdown_flag = 1;
}

void handle_sigusr1(int sig) {
	stats_flag = 1;
}

int main(int argc, char *argv[]) {
	clock_t start = clock();
	struct sigaction sa;
	sa.sa_handler = handle_sigint;
	sigemptyset(&sa.sa_mask);
	sa.sa_flags = 0;
	sigaction(SIGINT, &sa, NULL);

	int max_lines = -1;	// -1 means unlimited
	int verbose = 0;
	int buffer_size = 1024;
	int opt;
	while ((opt = getopt(argc, argv, "b:vh")) != -1){
		switch(opt) {
			case 'b':
				buffer_size = atoi(optarg);
				break;
			case 'v':
				verbose = 1;
				break;
			case 'h':
			default:
				printf("Usage: %s [-b size] [-v]\n", argv[0]);
				exit(1);
		}
	}
	char buffer[buffer_size];
	int line_count = 0;
	int char_count = 0;
	while(fgets(buffer, buffer_size, stdin) != NULL){
		line_count++;
		char_count += strlen(buffer);
		if(verbose == 1){
			printf("%s\n", buffer);
		}
	}
	clock_t end = clock();
	double cpu_time = ((double) (end - start)) / CLOCKS_PER_SEC;
	double lines_per_second = (double) line_count / cpu_time;
	fprintf(stderr, "Lines: %d\n", line_count);
	fprintf(stderr, "Chars: %d\n", char_count);
	fprintf(stderr, "Time: %lf sec\n", cpu_time);
	fprintf(stderr, "Lines per second: %lf\n", lines_per_second);
	return 0;
}
