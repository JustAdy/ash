#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define ASH_RL_BUFSIZE 1024
#define ASH_TOK_BUFSIZE 64
#define ASH_TOK_DELIM " \t\r\n\a"

void ashLoop();
char *ashReadLine();
char **ashSplitLine(char *line);
int ashExecute(char **args);
int ashLaunch(char **args);

// bultin commands
int ash_cd(char **args);
int ash_help(char **args);
int ash_exit(char **args);

// list of builtin commands
char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

int (*builtin_func[]) (char**) = {
    &ash_cd,
    &ash_help,
    &ash_exit
};

int ashNumBuiltins()
{
    return sizeof(builtin_str) / sizeof(char *);
}

int main(int argc, char const *argv[])
{
    ashLoop();
    return EXIT_SUCCESS;
}


void ashLoop()
{
    char *line;
    char **args;
    int status;

    do
    {
        printf("> ");
        line = ashReadLine();
        args = ashSplitLine(line);
        status = ashExecute(args);

        free(line);
        free(args);
    } while (status);     
}


// TODO: change to use getline()
char *ashReadLine()
{
    int bufsize = ASH_RL_BUFSIZE;
    int position = 0;
    char *buffer = malloc(sizeof(char) * bufsize);
    int c;

    if (!buffer)
    {
        fprintf(stderr, "ash: allocation error\n");
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        c = getchar();

        if (c == EOF || c == '\n')
        {
            buffer[position] = '\0';
            return buffer;
        }

        else
        {
            buffer[position] = c;
        }

        position++;

        // realocate buffer if size is exceeded
        if (position >= bufsize)
        {
            bufsize += ASH_RL_BUFSIZE;
            buffer = realloc(buffer, bufsize);
            
            if (!buffer)
            {
                fprintf(stderr, "ash: allocation error\n");
                exit(EXIT_FAILURE);
            }
        }
    }
}

char **ashSplitLine(char *line)
{
    int bufsize = ASH_TOK_BUFSIZE;
    int position = 0;
    char **tokens = malloc(bufsize * sizeof(char*));
    char *token;

    if (!tokens) 
    {
        fprintf(stderr, "ash: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, ASH_TOK_DELIM);
    while (token != NULL)
    {
        tokens[position] = token;
        position++;

        if (position >= bufsize)
        {
            bufsize += ASH_TOK_BUFSIZE;
            tokens = realloc(tokens, bufsize * sizeof(char*));
            
            if (!tokens) 
            {
                fprintf(stderr, "ash: allocation error\n");
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, ASH_TOK_DELIM);
    }

    tokens[position] = NULL;
    return tokens;
}

int ashLaunch(char **args)
{
    pid_t pid, wpid;
    int status;

    pid = fork();
    if (pid == 0)
    {
        if (execvp(args[0], args) == -1) perror("ash");
    
        exit(EXIT_FAILURE);
    }

    else if (pid < 0) perror("ash");

    else
    {
        do
        {
            wpid = waitpid(pid, &status, WUNTRACED);
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
        
    }
    
    return 1;
}

int ashExecute(char **args)
{
    // empty command
    if (args[0] == NULL) return 1;

    for (int i = 0; i < ashNumBuiltins(); i++)
    {
        if (strcmp(args[0], builtin_str[i]) == 0) return (*builtin_func[i])(args);
    }
    
    return ashLaunch(args);
}

// builtin function implementation
int ash_cd(char **args)
{
    if (args[1] == NULL) fprintf(stderr, "ash: expected argument to \"cd\"\n");
    else
    {
        if (chdir(args[1]) != 0) perror("ash");
    }

    return 1;
}

int ash_help(char **args)
{
    printf("Adam Šnajdr's ASH\n");
    printf("Type program names and arguments, and hit enter.\n");
    printf("The following are built in:\n");

    for (int i = 0; i < ashNumBuiltins(); i++) 
    {
        printf("  %s\n", builtin_str[i]);
    }

    printf("Use the man command for information on other programs.\n");
    return 1;
}

int ash_exit(char **args)
{
  return 0;
}