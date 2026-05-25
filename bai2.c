#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 9090

void* forward_thread(void* arg) {
    int* fds = (int*)arg;
    int from_fd = fds[0];
    int to_fd = fds[1];
    free(fds); 

    char buffer[2048];
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(from_fd, buffer, sizeof(buffer), 0);
        
        if (bytes_received <= 0) {
            printf("Client %d da ngat ket noi. Ngat luon Partner %d.\n", from_fd, to_fd);
            break;
        }
        
        send(to_fd, buffer, bytes_received, 0);
    }

    close(from_fd);
    close(to_fd);
    pthread_exit(NULL);
}

void start_chat_pair(int c1, int c2) {
    pthread_t t1, t2;

    int* pair1 = malloc(2 * sizeof(int));
    pair1[0] = c1; pair1[1] = c2;
    pthread_create(&t1, NULL, forward_thread, (void*)pair1);
    pthread_detach(t1); 
    int* pair2 = malloc(2 * sizeof(int));
    pair2[0] = c2; pair2[1] = c1;
    pthread_create(&t2, NULL, forward_thread, (void*)pair2);
    pthread_detach(t2);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    int waiting_client = -1; 
    printf("Chat Server (Multi-thread) dang chay o cong %d...\n", PORT);

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;

        if (waiting_client == -1) {
            waiting_client = client_fd;
            char *msg = "Waiting for a partner to connect...\n";
            send(client_fd, msg, strlen(msg), 0);
            printf("Client %d dang doi ghep cap...\n", client_fd);
        } else {
            int client1 = waiting_client;
            int client2 = client_fd;
            waiting_client = -1;

            char *ready_msg = "Connected to partner! You can start chatting now.\n";
            send(client1, ready_msg, strlen(ready_msg), 0);
            send(client2, ready_msg, strlen(ready_msg), 0);

            printf("Ghep cap thanh cong: %d <==> %d\n", client1, client2);
            start_chat_pair(client1, client2);
        }
    }

    close(server_fd);
    return 0;
}