/* server.c
Author      : Nidhi Goswami
Date        : 1-03-2026
Description : Server process for IPC Chat Application.
              Handles client registration using a FIFO (server_pipe)
              and stores clients in a linked list.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#define SERVER_FIFO "server_pipe"
#define BUFFER_SIZE 1024

typedef struct {
    char username[50];
    char message[256];
    char target[50];
    int type;
} Packet;
/*linked-list node for storing registered client details*/
typedef struct Client {
    char username[50];
    pid_t pid;
    char fifo_name[100];
    struct Client *next; /*pointer to next client node*/
} Client;

Client *client_head = NULL; /*head pointer of linked list of clients*/
/*
Author : Nidhi Goswami
Description:adds a new client to the linked list if PID is not already registered
*/
void add_client(char *username, pid_t pid, char *fifo)
{
    Client *temp = client_head;

    while (temp != NULL) {
        if (temp->pid == pid) {
            return;
        }
        temp = temp->next;
    }

    Client *new_client = (Client*)malloc(sizeof(Client));
    /*store client details in the new node*/
    strcpy(new_client->username, username);
    new_client->pid = pid;
    strcpy(new_client->fifo_name, fifo);
    /*insert new node at the beginning of linked list*/
    new_client->next = client_head;
    client_head = new_client;

    printf("Client Registered: %s | PID: %d | FIFO: %s\n",
           username, pid, fifo);
}
void remove_client(char *username)
{
    Client *temp = client_head;
    Client *prev = NULL;

    while (temp != NULL)
    {
        if (strcmp(temp->username, username) == 0)
        {
            if (prev == NULL)
                client_head = temp->next;
            else
                prev->next = temp->next;

            free(temp);
            printf("Client removed: %s\n", username);
            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

/*
Author:Nidhi Goswami
Description : prints all registered clients from the linked list
*/
void print_clients() {
    printf("----- Registered Clients -----\n");
    Client *temp = client_head;
    /*traverse linked list and print each client details*/
    while (temp != NULL) {
        printf("Username: %s | PID: %d | FIFO: %s\n",
         temp->username,
         temp->pid,
         temp->fifo_name);
        temp = temp->next;
    }
    printf("------------------------------\n");
}

/*
Author: Nidhi Goswami
Description: sends a private message packet to one specific target client
*/
void send_to_client(Packet *pkt)
{
    Client *temp = client_head;
    /*search the target client in linked list using username*/
    while (temp != NULL)
    {
        if (strcmp(temp->username, pkt->target) == 0)
        {
            /*open target client's private FIFO in write mode*/
            int fd = open(temp->fifo_name, O_WRONLY);

            if (fd >= 0)
            {   /*send packet to target client*/
                write(fd, pkt, sizeof(Packet));
                close(fd);
            }
            return;
        }
        temp = temp->next;
    }
}
/*
Author:Nidhi Goswami
Description : sends the same message packet to all registered clients
*/
void broadcast_message(Packet *pkt)
{
    Client *temp = client_head;
    /*traverse the complete linked list*/
    while (temp != NULL)
    {    /*open each client's FIFO one by one*/
        int fd = open(temp->fifo_name, O_WRONLY);

        if (fd >= 0)
        {
            write(fd, pkt, sizeof(Packet));
            close(fd);
        }
        /*move to next client*/
        temp = temp->next;
    }
}
void handle_server_exit(int sig)
{
    printf("\n[SERVER]: Shutting down...\n");

    Packet pkt;

    strcpy(pkt.username, "SYSTEM");
    strcpy(pkt.message, "Server is shutting down. Please reconnect later.");
    strcpy(pkt.target, "ALL");
    pkt.type = 1;

    Client *temp = client_head;

    while (temp != NULL)
    {
        int fd = open(temp->fifo_name, O_WRONLY);

        if (fd >= 0)
        {
            write(fd, &pkt, sizeof(pkt));
            close(fd);
        }

        temp = temp->next;
    }

    unlink(SERVER_FIFO);
    exit(0);
}

int main() {
    signal(SIGINT, handle_server_exit);
    char buffer[BUFFER_SIZE];
    /*create common server FIFO*/
    if (mkfifo(SERVER_FIFO, 0666) == -1) {
        printf("Server FIFO already exists\n");
    }

    printf("Server waiting for clients...\n");

    int fd = open(SERVER_FIFO, O_RDWR);

    if (fd < 0) {
        printf("Failed to open server FIFO\n");
        return 1;
    }

    Packet pkt;
   /*server keeps listening for clients*/
   while (1) {

    ssize_t bytes = read(fd, &pkt, sizeof(pkt));
    /*if no writer is connected, reopen FIFO and continue*/
    if (bytes == 0) {
        close(fd);
        fd = open(SERVER_FIFO, O_RDONLY);
        continue;
    }

    if (bytes < 0) {
        perror("Read error");
        continue;
    }

    if (bytes == sizeof(pkt)) {

         if (pkt.type == 0)
{
    char fifo[100];
    pid_t pid;

    sscanf(pkt.message, "%d %s", &pid, fifo);

    add_client(pkt.username, pid, fifo);
    print_clients();
}
else if (pkt.type == 1)
{
    if (strcmp(pkt.target, "ALL") == 0)
    {
        broadcast_message(&pkt);
    }
    else
    {
        send_to_client(&pkt);
    }
}
else if (pkt.type == 2)
{
    remove_client(pkt.username);

    Packet sys_pkt;

    strcpy(sys_pkt.username, "SYSTEM");
    sprintf(sys_pkt.message, "%s left chat", pkt.username);
    strcpy(sys_pkt.target, "ALL");
    sys_pkt.type = 1;

    broadcast_message(&sys_pkt);

    print_clients();
}


    }
}

    return 0;
}

