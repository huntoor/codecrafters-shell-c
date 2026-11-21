#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdarg.h>
#include <ctype.h>

#include "bin_helper.h"
#include "dynamic_arr_helper.h"

char *builtInCmds[] = 
{
	"echo",
	"exit",
	"type",
	"pwd",
	"cd",
};
int builtInCmdLen = (sizeof(builtInCmds) / sizeof(builtInCmds[0])) - 1;

typedef struct {
	char **args;
	char *outFile;
	char *outErrFile;
	bool isRedirectOut;
	bool isRedirectErr;
	bool isAppend;
} s_command;


void getCmd(char input[], char inputCmd[]);
bool isBuiltInCmd(char inputCmd[]);
char *getCWD();
//FILE *openFileWrite(const char *outFile);
//FILE *openFileAppend(const char *outFile);
FILE *openFile(const char *outFile, bool isAppend);

char **userInputTokenizer(char *userInput);
s_command *userInputParser(char **userInputTokens);
void freeCommand(s_command *cmd);
char *getUserInput();

void executeCommand(char *inputCmd, s_command *command, bool *isExitShell);

// char **initializeDarrString(size_t *capacity);
// int increaseSizeofDarrString(char ***arr, size_t arrLastIndex, size_t *capacity);
// int addStringToDarr(char ***dstArr, char **srcArr, size_t *arrLastIndex, size_t srcLen);

// char *initializeDarr(size_t *capacity);
// int increaseSizeofDarr(char **arr, size_t *capacity);
int main(int argc, char *argv[]) {

	char *userInput;
	char *inputCmd;
	bool isExitShell = false;

	while (!isExitShell) {
		if (isatty(STDIN_FILENO))
		{
			// Flush after every printf
			setbuf(stdout, NULL);
			printf("$ ");
		}

		userInput = getUserInput();
		if (userInput == NULL)
		{
			putchar('\n');
			isExitShell = true;

			continue;
		}
			
		char **tokenizedInput = userInputTokenizer(userInput);
		if (tokenizedInput[0] == NULL)
		{
			free(tokenizedInput);
			free(userInput);
			continue;
		}

		s_command *command = userInputParser(tokenizedInput);
		inputCmd = command->args[0];

		executeCommand(inputCmd, command, &isExitShell);

		for (int i = 0; tokenizedInput[i]; i++) {
			free(tokenizedInput[i]);
		}
		free(tokenizedInput);
		free(userInput);
		freeCommand(command);
	}

	return 0;
}

void executeCommand(char *inputCmd, s_command *command, bool *isExitShell)
{
		if (isBuiltInCmd(inputCmd)) // Look for built in CMDs
		{
			if (strncmp(inputCmd, "type", strlen("type")) == 0)
			{
				if (command->args[1] == NULL)
				{
					return;
				}
				char *binaryName = command->args[1];

				char *binaryLoc = getBinPath(binaryName, true);

				if (isBuiltInCmd(binaryName))
				{
					if (command->isRedirectOut)
					{
						FILE *fPtr = openFile(command->outFile, command->isAppend); 

						if (fPtr)
						{
							fprintf(fPtr, "%s is a shell builtin\n", binaryName);

							fclose(fPtr);
						}

					} else 
					{
						printf("%s is a shell builtin\n", binaryName);
					}
				} else {	
					if (binaryLoc == NULL)
					{
						if (command->isRedirectErr)
						{
							FILE *fPtr = openFile(command->outErrFile, command->isAppend); 
							if (fPtr)
							{
								fprintf(fPtr, "%s: not found\n", binaryName);

								fclose(fPtr);
							}

						} else {
							fprintf(stderr, "%s: not found\n", binaryName);
						}
					} else
					{
						if (command->isRedirectOut)
						{
							FILE *fPtr = openFile(command->outFile, command->isAppend); 
							if (fPtr)
							{
								fprintf(fPtr, "%s is a shell builtin\n", binaryName);

								fclose(fPtr);
							}

						} else 
						{
							printf("%s is %s\n", binaryName, binaryLoc);
						}
					}
				}
				free(binaryLoc);
			} else if (!strncmp(inputCmd, "exit", strlen("exit")))
			{
				*isExitShell = true;
			} else if (!strncmp(inputCmd, "echo", strlen("echo"))) 
			{
				if (command->isRedirectOut)
				{
					FILE *fPtr = openFile(command->outFile, command->isAppend); 
					
					printf("%i", command->isAppend);
					if (fPtr)
					{
						for (int i = 1; command->args[i]; i++)
						{
							if (i > 1)
							{
								fprintf(fPtr, " ");
							}
							fprintf(fPtr, "%s", command->args[i]);
						}
						fprintf(fPtr, "\n");

						fflush(fPtr);
						fclose(fPtr);
					}

				} else {
					for (int i = 1; command->args[i]; i++)
					{
						if (i > 1)
						{
							printf(" ");
						}
						printf("%s", command->args[i]);
					}
					printf("\n");
				}
			} else if (strncmp(inputCmd, "pwd", strlen("pwd")) == 0)
			{
				char *cwd = getcwd(NULL, 0);

				if (cwd != NULL)
				{
					if (command->isRedirectOut)
					{
						FILE *fPtr = openFile(command->outFile, command->isAppend); 
						if (fPtr)
						{
							fprintf(fPtr, "%s\n", cwd);

							fclose(fPtr);
						}
					} else {
						printf("%s\n", cwd);
					}
					free(cwd);
				} else {
					if (command->isRedirectErr)
					{
						FILE *fPtr = openFile(command->outErrFile, command->isAppend); 
						if (fPtr) {
							fprintf(fPtr, "Error getting current working Dir");

							fclose(fPtr);
						}

					} else {
							perror("Error getting current working Dir");
					}
				}

			} else if (strncmp(inputCmd, "cd", strlen("cd")) == 0)
			{
				if (command->args[1] == NULL)
				{
					char *homePath = getenv("HOME");
					if (chdir(homePath) != 0)
					{
						if (command->isRedirectErr)
						{
							FILE *fPtr = openFile(command->outErrFile, command->isAppend); 
							if (fPtr)
							{
								fprintf(fPtr, "cd: %s: No such file or directory\n", homePath);

								fclose(fPtr);
							}

						} else {
							fprintf(stderr, "cd: %s: No such file or directory\n", homePath);
						}
					}
				} else {
					if (chdir(command->args[1]) != 0)
					{	
						if (command->isRedirectErr)
						{
							FILE *fPtr = openFile(command->outErrFile, command->isAppend); 
							if (fPtr)
							{
								fprintf(fPtr, "cd: %s: No such file or directory\n", command->args[1]);

								fclose(fPtr);
							}

						} else {
							fprintf(stderr, "cd: %s: No such file or directory\n", command->args[1]);
						}
					}
				}
			}
		} else // look for the command in the PATH
		{
			char *binPathLoc = getBinPath(inputCmd, true);

			if (binPathLoc != NULL)
			{
				if (command->isRedirectOut && command->isRedirectErr)
				{
					FILE *fPtrOut = openFile(command->outFile, command->isAppend); 
					FILE *fPtrErr = openFile(command->outErrFile, command->isAppend); 

					if (fPtrErr && fPtrOut)
					{
						executeBinRedirect(binPathLoc, command->args, command->isRedirectOut, fPtrOut, command->isRedirectErr, fPtrErr);

						fclose(fPtrOut);
						fclose(fPtrErr);
					}
				} else if (command->isRedirectOut)
				{
					FILE *fPtrOut = openFile(command->outFile, command->isAppend); 
					if (fPtrOut)
					{
						executeBinRedirectOut(binPathLoc, command->args, command->isRedirectOut, fPtrOut);

						fclose(fPtrOut);
					}

				} else if (command->isRedirectErr)
				{
					FILE *fPtrErr = openFile(command->outErrFile, command->isAppend); 
					if (fPtrErr)
					{
						executeBinRedirectErr(binPathLoc, command->args, command->isRedirectErr, fPtrErr);

						fclose(fPtrErr);
					}
				} else {
					executeBin2(binPathLoc, command->args);
				}
			} else {
				if (command->isRedirectErr)
				{
					FILE *fPtr = openFile(command->outErrFile, command->isAppend); 
					if (fPtr)
					{
						fprintf(fPtr, "%s: command not found\n", inputCmd);

						fclose(fPtr);
					}

				} else {
					fprintf(stderr, "%s: command not found\n", inputCmd);
				}
			}
			free(binPathLoc);
		}
	return;
}

char **userInputTokenizer(char *userInput)
{
	enum parser_state {
		NORMAL,
		SINGLE_QUOTED, 
		DOUBLE_QUOTED, 
	} parser_state;

	enum parser_state parserState = NORMAL;
	
	size_t tmpCapacity = 255;
	size_t tmpIndex = 0;
	char *tmpInput = initializeDarr(&tmpCapacity);
	if (tmpInput == NULL)
	{
		perror("Error Allocating Memory for tokenizedInputArr");

		return NULL;
	}

	size_t capacity = 4;
	size_t index = 0;
	char **tokenizedInputArr = initializeDarrString(&capacity);
	if (tokenizedInputArr == NULL)
	{
		perror("Error Allocating Memory for tokenizedInputArr");

		free(tmpInput);
		return NULL;
	}
	
	char *userInputCpy = malloc(strlen(userInput) + 1);
	if (userInputCpy == NULL)
	{
		perror("Error Allocating Memory for userInputCpy");

		free(tokenizedInputArr);
		free(tmpInput);
		return NULL;
	}
	strcpy(userInputCpy, userInput);

	for (char *c = userInputCpy; *c; c++)
	{
		char *prevChar = (c == userInputCpy) ? c : c - 1;
		char *nextChar = (*c == '\0') ? c : c + 1;
		if (index + 1 >= capacity)
		{
			if (increaseSizeofDarrString(&tokenizedInputArr, index, &capacity) == -1)
			{
				free(tmpInput);
				free(tokenizedInputArr);
				free(userInputCpy);

				return NULL;
			}
		}


		if (tmpIndex + 1 >= tmpCapacity)
		{
			if (increaseSizeofDarr(&tmpInput, &tmpCapacity) == -1)
			{
				free(tokenizedInputArr);
				free(userInputCpy);

				return NULL;
			}
		}

		if (parserState == NORMAL)
		{
			if (*c == '\\' && *nextChar != '\0')
			{
				c++;
				tmpInput[tmpIndex] = *c;
				tmpIndex++;	

				continue;
			}
			if (*c == '\'')
			{
				parserState = SINGLE_QUOTED;

				continue;
			} else if (*c == '"')
			{
				parserState = DOUBLE_QUOTED;

				continue;
			}

			if (!isspace(*c))
			{
				if (*c == '~' && tmpIndex == 0)
				{
					char *homePath = getenv("HOME");

					if (homePath != NULL)
					{
						for (int i = 0; homePath[i]; i++)
						{
							if (tmpIndex + 1 >= tmpCapacity)
							{
								if (increaseSizeofDarr(&tmpInput, &tmpCapacity) == -1)
								{
									free(tokenizedInputArr);
									free(userInputCpy);

									return NULL;
								}
							}

							tmpInput[tmpIndex] = homePath[i];
							tmpIndex++;
						}
					}

				} else {
					tmpInput[tmpIndex] = *c;
					tmpIndex++;	
				}
			}

			if (isspace(*c) && tmpIndex > 0)
			{
				tmpInput[tmpIndex] = '\0';
				tmpIndex = 0;

				if (addStringToDarr(&tokenizedInputArr, &tmpInput, &index, (strlen(tmpInput))) == -1)
				{
					perror("Error Allocating Memory tokenizedInputArr");	

					free(userInputCpy);
					free(tokenizedInputArr);
					return NULL;
				}
				continue;
			}
		}

		
		if (parserState == SINGLE_QUOTED)
		{
			if (*c == '\'' && *nextChar == ' ')
			{
				if (tmpIndex > 0)
				{
					tmpInput[tmpIndex] = '\0';
					tmpIndex = 0;

					if (addStringToDarr(&tokenizedInputArr, &tmpInput, &index, (strlen(tmpInput))) == -1)
					{
						perror("Error Allocating Memory tokenizedInputArr");	

						free(userInputCpy);
						free(tokenizedInputArr);
						return NULL;
					}
				}

				parserState = NORMAL;

				continue;
			}
			
			if (*c != '\'')
			{
				tmpInput[tmpIndex] = *c;
				tmpIndex++;
			}
		}

		if (parserState == DOUBLE_QUOTED)
		{
			if (*c == '\\' && *nextChar != '\0')
			{
				if (*nextChar == '$' || *nextChar == '\\' 
					|| *nextChar == '"' || *nextChar == '`' || *nextChar == ' ')
				{
					c++; 
					tmpInput[tmpIndex] = *c;
					tmpIndex++;
					continue;

				} else if (*nextChar == '\n') {
					c++;
					continue;
				}
			}

			if (*c == '"' && isspace(*nextChar))
			{
				if (tmpIndex > 0)
				{
					tmpInput[tmpIndex] = '\0';
					tmpIndex = 0;

					if (addStringToDarr(&tokenizedInputArr, &tmpInput, &index, (strlen(tmpInput))) == -1)
					{
						perror("Error Allocating Memory tokenizedInputArr");	

						free(userInputCpy);
						free(tokenizedInputArr);
						return NULL;
					}
				}
				
				parserState = NORMAL;

				continue;
			}

			if (*c != '"')
			{
				tmpInput[tmpIndex] = *c;
				tmpIndex++;
			}

		}
	}
	
	if (tmpIndex != 0)
	{
		tmpInput[tmpIndex] = '\0';
		tmpIndex = 0;

		if (index + 1 > capacity)
		{
			if (increaseSizeofDarrString(&tokenizedInputArr, index, &capacity) == -1)
			{
				free(tmpInput);
				free(tokenizedInputArr);
				free(userInputCpy);

				return NULL;
			}
		}

		if (addStringToDarr(&tokenizedInputArr, &tmpInput, &index, (strlen(tmpInput))) == -1)
		{
			perror("Error Allocating Memory tokenizedInputArr");	

			free(userInputCpy);
			free(tokenizedInputArr);
			return NULL;
		}
	}

	tokenizedInputArr[index] = NULL;

	free(userInputCpy);
	free(tmpInput);

//	for (int i = 0; i < index; i++)
//	{
//		printf("Token :%s\n", tokenizedInputArr[i]);
//	}

	return tokenizedInputArr;
}

s_command *userInputParser(char **userInputTokens)
{
	s_command *cmd = calloc(1, sizeof(*cmd));
	
	size_t capacity = 4;
	size_t index = 0;
	cmd->args = initializeDarrString(&capacity);

	if (cmd->args == NULL)
	{
		perror("Error Allocating Memory");
		
		return NULL;
	}

	for (int i = 0; userInputTokens[i]; i++) {
		if (strcmp(userInputTokens[i], ">") == 0 || strcmp(userInputTokens[i], "1>") == 0 || strcmp(userInputTokens[i], ">>") == 0)
		{
			cmd->isRedirectOut = true;
			if (strcmp(userInputTokens[i], ">>") == 0)
			{
				cmd->isAppend = true;
			}
			
			i++;
			if (userInputTokens[i] == NULL)
			{
				break;
			} else {
				size_t outFileLen = strlen(userInputTokens[i]) + 1;
				cmd->outFile = malloc(outFileLen);
				if (cmd->outFile == NULL)
				{
					perror("Error Allocating Memory for cmd->outFile");

					return NULL;
				}

				strcpy(cmd->outFile, userInputTokens[i]);
			}
			continue;
		}  else if (strcmp(userInputTokens[i], "2>") == 0 || strcmp(userInputTokens[i], "2>>") == 0) 
		{
			cmd->isRedirectErr = true;
			if (strcmp(userInputTokens[i], "2>>") == 0)
			{
				cmd->isAppend = true;
			}

			i++;
			if (userInputTokens[i] == NULL)
			{
				break;
			} else {
				size_t outFileLen = strlen(userInputTokens[i]) + 1;
				cmd->outErrFile = malloc(outFileLen);
				if (cmd->outErrFile == NULL)
				{
					perror("Error Allocating Memory for cmd->outFile");

					return NULL;
				}

				strcpy(cmd->outErrFile, userInputTokens[i]);
			}
			continue;
		}

		if (index + 1 >= capacity)
		{
			increaseSizeofDarrString(&cmd->args, index, &capacity);
		}
		addStringToDarr(&cmd->args, &userInputTokens[i], &index, strlen(userInputTokens[i]));
	}

	return cmd;
}

void freeCommand(s_command *cmd)
{
	if (cmd == NULL) return;

	if (cmd->args != NULL)
	{
		for (size_t i = 0; cmd->args[i]; i++) {
			free(cmd->args[i]);
		}
		free(cmd->args);
	}

	free(cmd->outFile);
	free(cmd->outErrFile);
	free(cmd);
}

void getCmd(char input[], char inputCmd[])
{
	int endOfCmd = strcspn(input, " ");
	int i = 0;

	while (i < endOfCmd) {
		inputCmd[i] = input[i];

		i++;
	}
	inputCmd[i] = '\0';
}

bool isBuiltInCmd(char inputCmd[])
{
	for (int i = 0; i <= builtInCmdLen; i++)
	{
		if (!strcmp(inputCmd, builtInCmds[i]))
		{
			return true;
		}
	}	
	return false;	
}

char *getUserInput()
{
	int input;

	size_t capacity = 128;
	size_t index = 0;

	char *userInput = malloc(sizeof(char) * capacity);
	if (userInput == NULL) {
		perror("Memeory Allocating for userInput Failed");

		return NULL;
	}
	
	while (1) {
		input = getchar();
		if (index >= capacity) {
			capacity *= 2;

			char *tmp = realloc(userInput, (sizeof(char) * capacity));
			if (tmp == NULL) {
				perror("Memeory Allocating Failed");

				free(userInput);
				return NULL;
			}

			userInput = tmp;
		}
		
		if (input == EOF && index == 0)
		{
			free(userInput);

			return NULL;
		}

		if (input == '\n' || input == EOF)
		{
			userInput[index] = '\0';
			index++;

			break;
		}

		userInput[index] = input;
		index++;
	}

	return userInput;
}

FILE *openFile(const char *outFile, bool isAppend)
{
	FILE *fPtr;

	if (isAppend) {
		fPtr = fopen(outFile, "a");
		if (fPtr == NULL)
		{
			perror("Failed to open append file");

			return NULL;
		}
	} else {
		fPtr = fopen(outFile, "w");
		if (fPtr == NULL)
		{
			perror("Failed to open write file");

			return NULL;
		}
	}

	return fPtr;
}

//FILE *openFileWrite(const char *outFile)
//{
//	FILE *fPtr;
//	
//	fPtr = fopen(outFile, "w");
//	if (fPtr == NULL)
//	{
//		perror("Failed to open file");
//
//		return NULL;
//	}
//
//	return fPtr;	
//}
//
//FILE *openFileAppend(const char *outFile)
//{
//	FILE *fPtr;
//	
//	fPtr = fopen(outFile, "a");
//	if (fPtr == NULL)
//	{
//		perror("Failed to open file for append");
//
//		return NULL;
//	}
//
//	return fPtr;	
//}

