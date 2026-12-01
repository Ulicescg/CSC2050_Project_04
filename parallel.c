#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sys/wait.h>

//processes limiter
void limit_fork(rlim_t max_procs) {
        struct rlimit rl;
        if (getrlimit(RLIMIT_NPROC, &rl)) {
                perror("getrlimit");
                exit(1);
        }
        rl.rlim_cur = max_procs;
        if (setrlimit(RLIMIT_NPROC, &rl)) {
                perror("setrlimit");
                exit(1);
        }
}

//splits line into tokens
//read characters from buf until it hits a space or new line
//token string array points to address of buf
//return tokens count 
int getTokens(char *buf, char *token[3]) {
	int count = 0;
	int i = 0;

	while (buf[i] != '\0' && count < 3) {
		//if it hits a space skip position 
		while (buf[i] == ' ' || buf[i] == '\n') {
			i++;
		}

		//stop when it hits null character	
		if (buf[i] == '\0') {
			break;
		}

		token[count] = &buf[i];
		count++;

		//increment position while current position is not a space and new line
		while (buf[i] != ' ' && buf[i] != '\n' && buf[i] != '\0') {
			i++;
		}

		//add null character at end of a token
		if (buf[i] != '\0') {
			buf[i] = '\0';
			i++;
		}
	}
	return count;
}

//runs execlp and calls curl with arguments based on token count
void runCurl (char *token[3], int count) {
	if (count == 3) {
		execlp("curl", "curl", "-m", token[2], "-o", token[0], "-s", token[1], NULL);
	} else {
		execlp("curl", "curl", "-o", token[0], "-s", token[1], NULL);
	}
	perror("execlp");
	exit(1);
}


int main(int argc, char* argv[]) {
	//makes sure 2 cmd line arguments are entered
        if (argc < 3) {
                printf("Usage: %s <filename> <integer>\n", argv[0]);
                exit(1);
        }

	//set a limit of  30 processes
        limit_fork(30);

	char *filename = argv[1];

	//convert string to int
        char *endptr;
        int max = strtol(argv[2], &endptr, 10);

	//if max is less than one end program
        if (max < 1) {
                printf("Must enter a postive integer");
                exit(0);
        }

	//open file and check if it opened successfully
	FILE *fp = fopen(filename, "r");
	if (fp == NULL) {
		perror("fopen");
		exit(1);

	}

	//buffer, processes counter and current line from file
	char buf[200];
	int current = 0;
	int lineNum = 1;


	while (fgets(buf, sizeof(buf), fp) != NULL) {
		char *tokens[3] = {NULL};

		//if current line does not have filename and url skip that line
		int count = getTokens(buf, tokens);
		if (count < 2) {
			continue;
		}	

		//wait for child process to end if it reaches max set by command line arg
		while (current >= max) {
			wait(NULL);
			current --;
		}

		pid_t pid;
		if ((pid = fork()) < 0) {
			perror("fork");
			exit(1);
		} else if (pid == 0) {
			runCurl(tokens, count);
		} else {
			printf("process %d processing line %d\n", pid, lineNum);
			current++;
			lineNum++;
		}
	}

	//wait for remaining child processes to end
	while (current > 0) {
		wait(NULL);
		current--;
	}

	fclose(fp);
        return 0;
}

