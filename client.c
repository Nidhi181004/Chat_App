/* client.c
Author      : Nidhi Goswami
Date        : 4-03-2026
Description : Client process for IPC Chat Application.
              Registers with server using server FIFO.
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <signal.h>
#include<pthread.h>
#define SERVER_FIFO "server_pipe"
#define BUFFER_SIZE 1024
char fifo_name[100];
char username_global[50];
char input_buffer[256] = "";
/*packet structure used for communication between client and server*/
typedef struct {
    char username[50];
    char message[256];
    char target[50];
    int type;
} Packet;


/*
Author: Nidhi Goswami
Date : 6-03-2026
Description : thread function to continuously take user input and send it to server
*/

void* send_thread(void *arg)
{
    int fd;
    Packet pkt;

    while (1)
{
    printf("> ");
    fflush(stdout);

    if (fgets(input_buffer, sizeof(input_buffer), stdin) == NULL)
        continue;

    input_buffer[strcspn(input_buffer, "\n")] = 0;

    if (strlen(input_buffer) == 0)
        continue;

    strcpy(pkt.username, (char*)arg);
    strcpy(pkt.message, input_buffer);
    pkt.type = 1;
    strcpy(pkt.target, "ALL");

    /* check input_buffer*/
    if (input_buffer[0] == '@')
    {
        char *space = strchr(input_buffer, ' ');

        if (space != NULL)
        {
            int len = space - input_buffer - 1;

            strncpy(pkt.target, input_buffer + 1, len);
            pkt.target[len] = '\0';

            strcpy(pkt.message, space + 1);
        }
    }
    else
    {
        strcpy(pkt.message, input_buffer);
    }

    int fd = open(SERVER_FIFO, O_WRONLY | O_NONBLOCK);

    if (fd >= 0)
    {
        write(fd, &pkt, sizeof(pkt));
        close(fd);
    }
}
}

/*
Author: Nidhi Goswami
Date:6-3-2025
Description:thread function to continuously receive messages from server
*/
void* receive_thread(void *arg)
{
    int fd;
    Packet pkt;

    fd = open(fifo_name, O_RDONLY);

    while (1)
    {
        ssize_t bytes = read(fd, &pkt, sizeof(pkt));

        if (bytes == 0)
        {
            close(fd);
            fd = open(fifo_name, O_RDONLY);
            continue;
        }
        else if (bytes > 0)
        {
            printf("%s:%s\n", pkt.username, pkt.message);
            fflush(stdout);
        }
    }
}

void handle_exit(int sig)
{
    Packet pkt;

    strcpy(pkt.username, username_global);
    strcpy(pkt.message, "EXIT");
    strcpy(pkt.target, "ALL");
    pkt.type = 2;

    int fd = open(SERVER_FIFO, O_WRONLY | O_NONBLOCK);
    if (fd >= 0)
    {
        write(fd, &pkt, sizeof(pkt));
        close(fd);
    }

    unlink(fifo_name);  /* delete FIFO */

    printf("\nExiting...\n");
    exit(0);
}
int main() {
    setbuf(stdout, NULL);
    char username[50];
    char buffer[BUFFER_SIZE];
    pid_t pid = getpid();
    fflush(stdout);
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = 0;


    strcpy(username_global, username);
    signal(SIGINT, handle_exit);
    /*create unique FIFO name using client PID*/
    sprintf(fifo_name,"client_%d_fifo",pid);

    mkfifo(fifo_name,0666);

    Packet pkt;

    strcpy(pkt.username, username);
    sprintf(pkt.message, "%d %s", pid, fifo_name);
    pkt.type = 0;

    int fd;

/*Retry connecting to server*/
        int retries = 3;

       while (retries--)
      {
        fd = open(SERVER_FIFO, O_WRONLY | O_NONBLOCK);

      if (fd >= 0)
        break;

    printf("[SYSTEM]: Waiting for server...\n");
    sleep(1);
   }

if (fd < 0)
{
    printf("\n[SYSTEM]: Server not available. Please start server first.\n");
    exit(1);
}

write(fd, &pkt, sizeof(pkt));
close(fd);

    pthread_t send_tid, recv_tid;
   /*create sender and receiver threads*/
   pthread_create(&send_tid, NULL, send_thread, username);
   pthread_create(&recv_tid, NULL, receive_thread, username);
   /*keep main thread waiting so process does not exit*/
   pthread_join(send_tid, NULL);
   pthread_join(recv_tid, NULL);

   return 0;

}

