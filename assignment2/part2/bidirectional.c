#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main() {
	int pipe1[2];	// Parent to child
	int pipe2[2];	// Child to parent
	pid_t pid;
	char read_message[100];
	char write_message[100];

	pipe(pipe1);
	if (pipe(pipe1) == -1){
		printf("Error: Could not create pipe\n");
		return 1;
	}
	pipe(pipe2);
	if (pipe(pipe2) == -1){
		printf("Error: Could not create pipe\n");
		return 1;
	}
	pid= fork();

	if (pid == -1) {
		perror("fork failed");
	}
	if (pid == 0) {
		// Child process
		printf("I'm the child process\n");
		close(pipe1[1]);	// Close write end of pipe1
		close(pipe2[0]);	// CLose read end of pipe2
		read(pipe1[0], read_message, 100);
		write(pipe2[1], write_message, strlen(write_message) + 1);
		close(pipe1[0]);
		close(pipe2[1]);
	} else {
		// Parent process
		printf("I'm the parent process\n");
		close(pipe1[0]);	// Close read end of pipe1
		close(pipe2[1]);	// Close write end of pipe2
		write(pipe1[1], write_message, strlen(write_message) + 1 );
		wait(NULL);
		read(pipe2[0], read_message, 100);
		close(pipe1[1]);
		wait(NULL);
		close(pipe2[0]);
	}

	return 0;
}
