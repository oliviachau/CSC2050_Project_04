#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <string.h>

int main(int argc, char *argv[]){
	if(argc != 3){
		printf("Must provide exactly 2 arguments\n");
		exit(1);
	}
	
	char *endptr;
	int max_processes = strtol(argv[2], &endptr, 10);
	if(max_processes < 1){
		printf("Maximum number of processes must be at least 1\n");
		exit(1);
	}

	FILE *fp = fopen(argv[1], "r");
	if(fp == NULL){
		perror("fopen failed");
		exit(1);
	}

	pid_t pid;
	int active_processes = 0;	
	int line_num = 0;
	char line[2048];
	while(fgets(line, sizeof(line), fp) != NULL){
		line_num++;
		if(active_processes == max_processes){
			wait(NULL);
			active_processes--; //once one process finishes after wait
		}
		//strip newline character
		char *newline = strchr(line, '\n');
		if(newline != NULL){
			*newline = '\0';
		}

		char *space1 = strchr(line, ' ');
		if(space1 == NULL){
			printf("File not formatted correctly\n");
		}
		*space1 = '\0';

		char *filename = line;
		char *url = space1 + 1;
		char *seconds = NULL;
		int has_seconds = 0;
		
		char *space2 = strchr(url, ' ');
                if(space2 != NULL){
                        *space2 = '\0';
                        seconds = space2 + 1;
                        has_seconds = 1;
                }
		
		//create child process
		pid = fork();
		if(pid < 0){
			perror("fork failed");
			exit(1);
		}
		else if(pid == 0){
			if(has_seconds == 1){
				char *args[] = {"curl", "-m", seconds, "-o", filename, "-s", url, NULL};
				execvp("curl", args);
			}
			else{
				char *args[] = {"curl", "-o", filename, "-s", url, NULL};
				execvp("curl", args);
			}

			perror("execvp failed");
			exit(1);
		}
		else{
			printf("process %d processing line #%d\n", pid, line_num);
			active_processes++;
		}
	}

	while(active_processes > 0){
		wait(NULL);
		active_processes--;
	}

	fclose(fp);
	return 0;
}
