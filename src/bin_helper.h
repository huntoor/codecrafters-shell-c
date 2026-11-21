#include <stdio.h>


bool isBinReadable(const char *fileName);
bool isBinExecutable(const char* fileName);
bool isBinWritable(const char* fileName);
bool isBinExist(const char *fileName);
char *getBinPath(const char *binName, bool isBinExec);
void executeBin(const char* inputCmdPath, const char *userInput);
void executeBin2(const char* inputCmdPath, char *const *userInputArgs);
void executeBinRedirectOut(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectOut, 
		FILE *fPtrOut);
void executeBinRedirectErr(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectErr, 
		FILE *fPtrErr);
void executeBinRedirect(const char* inputCmdPath, 
		char *const *userInputArgs, 
		bool isRedirectOut, 
		FILE *fPtrOut, 
		bool isRedirectErr, 
		FILE *fPtrErr);
