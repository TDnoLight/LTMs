#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_CLIENTS 100
#define BUFFER_SIZE 2048

int clients[MAX_CLIENTS];
int client_count = 0;
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
void send_to_all(char *msg, int curr_sender) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] != curr_sender) {
            send(clients[i], msg, strlen(msg), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg) {
    int cli_sock = *(int *)arg;
    free(arg); 
    char buf[BUFFER_SIZE];
    int nbytes;
    char *welcome = "--- Welcome to Chat Room ---\n";
    send(cli_sock, welcome, strlen(welcome), 0);
    while ((nbytes = recv(cli_sock, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[nbytes] = '\0';
        printf("Log: Received %d bytes: %s", nbytes, buf); 
        send_to_all(buf, cli_sock);
    }

    printf("Log: Client %d disconnected.\n", cli_sock);
    close(cli_sock);

    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] == cli_sock) {
            clients[i] = clients[client_count - 1];
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);

    return NULL;
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(8888)
    };
    
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_sock, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }
    
    printf("Chat Server running on port 8888...\n");

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        
        if (sock < 0) {
            perror("Accept failed");
            continue;
        }

        pthread_mutex_lock(&clients_mutex);
        if (client_count < MAX_CLIENTS) {
            clients[client_count++] = sock;
            printf("Log: New client connected, socket fd: %d. Total clients: %d\n", sock, client_count);

            int *cli_sock = malloc(sizeof(int));
            *cli_sock = sock;

            pthread_t tid;
            if (pthread_create(&tid, NULL, handle_client, cli_sock) == 0) {
                pthread_detach(tid); 
            } else {
                free(cli_sock);
                close(sock);
                client_count--; 
            }
        } else {
            printf("Log: Server full. Rejected connection.\n");
            close(sock);
        }
        pthread_mutex_unlock(&clients_mutex); 
    }

    close(server_sock);
    return 0;
}