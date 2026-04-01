#include <stdio.h>
#include <string.h>
#include "ui.h"

#define MAX_MSG 100
#define MAX_USERS 20

char chat_history[MAX_MSG][300];
int msg_count = 0;

char users[MAX_USERS][50];
int user_count = 0;

void add_message(char *user, char *msg)
{
    if (msg_count < MAX_MSG)
    {
        snprintf(chat_history[msg_count], 300, "%s:%s", user, msg);
        msg_count++;
    }
}

/* add user (no duplicate) */
void add_user(char *user)
{
    for (int i = 0; i < user_count; i++)
    {
        if (strcmp(users[i], user) == 0)
            return;
    }

    if (user_count < MAX_USERS)
    {
        strcpy(users[user_count++], user);
    }
}

void draw_ui(char *username, char *input)
{
    printf("\033[H\033[J");  // clear screen

    printf("══════════════════════════════════════════════\n");
    printf(" IPC CHAT  |  User: %s\n", username);
    printf("══════════════════════════════════════════════\n\n");

    int start = (msg_count > 10) ? msg_count - 10 : 0;

    for (int i = start; i < msg_count; i++)
    {
        char temp[300];
        strcpy(temp, chat_history[i]);

        char *user = strtok(temp, ":");
        char *msg = strtok(NULL, "");

       if (user && msg)
       {
         printf(" [%-10s] %s\n", user, msg);
       }

    }

    printf("\n----------------------------------------------\n");
    printf(" Type message (Enter to send, Ctrl+C to exit)\n");
    printf(" > %s", input);

    fflush(stdout);
}

