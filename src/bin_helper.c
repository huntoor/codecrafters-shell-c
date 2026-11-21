#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdarg.h>

#include "./bin_helper.h"

bool isBinReadable(const char *fileName)
{
	FILE *file = fopen(fileName, "rb");
	if (file == NULL)
	{
		return false;
	}
	fclose(file);
	return true;
}

bool isBinExecutable(const char *fileName)
{
	//printf("FILENAME: %s\n", fileName);
	if (access(fileName, X_OK) == 0)
	{
		return true;
	}
	return false;
}

bool isBinWritable(const char *fileName)
{
	if (access(fileName, W_OK) == 0)
	{
		return true;
	}
	return false;
}

bool isBinExist(const char *fileName)
{
	if (access(fileName, F_OK) == 0)
	{
		return true;
	}
	return false;
}

char *getBinPath(const char *binName, bool isBinExec)
{
	const char *envPath = getenv("PATH");
#ifdef __unix__
	const char *envPathDelim = ":";
#elif __APPLE__
	const char *envPathDelim = ":";
#elif _WIN32
	const char *envPathDelim = ";";
#endif

	char *envPathCpy = malloc(strlen(envPath) + 1);
	strcpy(envPathCpy, envPath);

	bool foundBin = false;

	char *token = strtok(envPathCpy, envPathDelim);
	while (token != NULL)
	{
		char *binaryPath = malloc(strlen(token) + strlen(binName) + 2);
		if (binaryPath == NULL)
		{
			fprintf(stderr, "Error Allocating Memeory for binaryName");
			free(envPathCpy);
			return NULL;
		}
		strcpy(binaryPath, token);
		strcat(binaryPath, "/");
		strcat(binaryPath, binName);
		strcat(binaryPath, "\0");
// if isBinExec is set the we need to return the bin that is executable or return empty string
// if isBinExec is not set then just return bin the exists
		if (isBinExist(binaryPath))
		{
			if (!isBinExec)
			{
				free(envPathCpy);
				return binaryPath;
			}

			foundBin = true;

			if (isBinExecutable(binaryPath))
			{
				free(envPathCpy);
				return binaryPath;
			}
		}

		token = strtok(NULL, envPathDelim);
		free(binaryPath);
	}

	if (foundBin)
	{
		free(envPathCpy);
		return "";
	}

	free(envPathCpy);
	return NULL;
}

void executeBin2(const char* inputCmdPath, char *const *userInputArgs)
{
	pid_t pid = fork();
	if (pid == -1)
	{
		perror("Fork Error");
		return;
	}

	if (pid == 0)
	{
		int exevRes = execv(inputCmdPath, userInputArgs);
	} else {
		waitpid(pid, NULL, 0);
	}
}
void executeBinRedirectOut(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectOut, 
		FILE *fPtrOut)
{
	int linkOut[2];
	if (pipe(linkOut) == -1)
	{
		perror("STDOUT Pipe Error");

		return;
	}

	pid_t pid = fork();
	if (pid == -1)
	{
		close(linkOut[0]);
		close(linkOut[1]);
		perror("Fork Error");

		return;
	}

	if (pid == 0)
	{
		if (isRedirectOut)
		{
			close(linkOut[0]);
			if (dup2(linkOut[1], STDOUT_FILENO) == -1)
			{
				perror("Error dub2 STDOUT");

				_exit(127);
			}
			close(linkOut[1]);
		} else {
			close(linkOut[0]);
			close(linkOut[1]);
		}
		
		execv(inputCmdPath, userInputArgs);
		perror("execv redirect error");

		_exit(127);

	} else {
		close(linkOut[1]);

		char buff[4096];
		ssize_t bytesRead;

		if (isRedirectOut)
		{
			while ((bytesRead = read(linkOut[0], buff, sizeof(buff))) > 0) {
				fwrite(buff, 1, bytesRead, fPtrOut);
			}

			if (bytesRead == -1)
			{
				perror("Error read from STDOUT pipe");
			}
		}	

		close(linkOut[0]);

		waitpid(pid, NULL, 0);
	}
	return;

}

void executeBinRedirectErr(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectErr, 
		FILE *fPtrErr)
{
	int linkErr[2];
	if (pipe(linkErr) == -1)
	{
		perror("STDERR Pipe Error");

		return;
	}

	pid_t pid = fork();
	if (pid == -1)
	{
		close(linkErr[0]);
		close(linkErr[1]);
		perror("Fork Error");

		return;
	}

	if (pid == 0)
	{
		if (isRedirectErr)
		{
			close(linkErr[0]);
			if (dup2(linkErr[1], STDERR_FILENO) == -1)
			{
				perror("Error dub2 STDERR");

				_exit(127);
			}
			close(linkErr[1]);

		} else {
			close(linkErr[0]);
			close(linkErr[1]);
		}
		
		execv(inputCmdPath, userInputArgs);
		perror("execv redirect error");

		_exit(127);

	} else {
		close(linkErr[1]);

		char buff[4096];
		ssize_t bytesRead;

		if (isRedirectErr)
		{
			while ((bytesRead = read(linkErr[0], buff, sizeof(buff))) > 0) {
				fwrite(buff, 1, bytesRead, fPtrErr);
			}
			if (bytesRead == -1)
			{
				perror("Error read from STDERR pipe");
			}
		}	

		close(linkErr[0]);

		waitpid(pid, NULL, 0);
	}
	return;
}

void executeBinRedirect(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectOut, 
		FILE *fPtrOut, 
		bool isRedirectErr, 
		FILE *fPtrErr)
{
	int linkOut[2];
	if (pipe(linkOut) == -1)
	{
		perror("STDOUT Pipe Error");

		return;
	}

	int linkErr[2];
	if (pipe(linkErr) == -1)
	{
		close(linkOut[0]);
		close(linkOut[1]);
		perror("STDERR Pipe Error");

		return;
	}

	pid_t pid = fork();
	if (pid == -1)
	{
		close(linkOut[0]);
		close(linkOut[1]);
		close(linkErr[0]);
		close(linkErr[1]);
		perror("Fork Error");

		return;
	}

	if (pid == 0)
	{
		if (isRedirectOut)
		{
			close(linkOut[0]);
			if (dup2(linkOut[1], STDOUT_FILENO) == -1)
			{
				perror("Error dub2 STDOUT");

				_exit(127);
			}
			close(linkOut[1]);
		} else {
			close(linkOut[0]);
			close(linkOut[1]);
		}

		if (isRedirectErr)
		{
			close(linkErr[0]);
			if (dup2(linkErr[1], STDERR_FILENO) == -1)
			{
				perror("Error dub2 STDERR");

				_exit(127);
			}
			close(linkErr[1]);

		} else {
			close(linkErr[0]);
			close(linkErr[1]);
		}
		
		execv(inputCmdPath, userInputArgs);
		perror("execv redirect error");

		_exit(127);

	} else {
		close(linkOut[1]);
		close(linkErr[1]);

		char buff[4096];
		ssize_t bytesRead;

		if (isRedirectOut)
		{
			while ((bytesRead = read(linkOut[0], buff, sizeof(buff))) > 0) {
				fwrite(buff, 1, bytesRead, fPtrOut);
			}

			if (bytesRead == -1)
			{
				perror("Error read from STDOUT pipe");
			}
		}	

		if (isRedirectErr)
		{
			while ((bytesRead = read(linkErr[0], buff, sizeof(buff))) > 0) {
				fwrite(buff, 1, bytesRead, fPtrErr);
			}
			if (bytesRead == -1)
			{
				perror("Error read from STDERR pipe");
			}
		}	

		close(linkOut[0]);
		close(linkErr[0]);

		waitpid(pid, NULL, 0);
	}
	return;
}

void executeBin(const char* inputCmdPath, const char *userInput)
{
	char *userInputCpy = malloc(strlen(userInput));
	strcpy(userInputCpy, userInput);

	char **args = NULL;
	int index = 0;

	char *token = strtok(userInputCpy, " ");
	while (token != NULL)
	{
		char **tmp = realloc(args, ((index + 2) * sizeof(char*)));
		if (tmp == NULL)
		{
			free(args);
			free(userInputCpy);

			perror("Error Allocating Memeory for args");
			return;
		}
	
		args = tmp;
		args[index] = token;
		index++;
		args[index] = NULL;

		token = strtok(NULL, " ");
	}

	pid_t pid = fork();

	if (pid == 0)
	{
		int exevRes = execv(inputCmdPath, args);
	} else {
		waitpid(pid, NULL, 0);
	}
	
	free(args);
	free(userInputCpy);
}
