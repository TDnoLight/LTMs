#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define THREAD_POOL_SIZE 5

int listener;
pthread_mutex_t accept_mutex = PTHREAD_MUTEX_INITIALIZER;

void *worker_thread(void *arg) {
    int thread_id = *(int *)arg;
    free(arg);
    
    while (1) {
        pthread_mutex_lock(&accept_mutex);
        int client = accept(listener, NULL, NULL);
        pthread_mutex_unlock(&accept_mutex);

        if (client < 0) continue;
        printf("[Thread %d] New client connected: %d\n", thread_id, client);

        char buf[1024];
        int ret = recv(client, buf, sizeof(buf) - 1, 0);
        if (ret > 0) {
            buf[ret] = '\0';

            printf("[Thread %d] Request:\n%s\n", thread_id, buf);
        }
        char *msg = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n<html><body><h1>Xin chao cac ban từ Prethreading Server!</h1></body></html>";
        send(client, msg, strlen(msg), 0);
        
        close(client);
    }
    return NULL;
}

int main() {
    listener = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(8080) };
    
    bind(listener, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(listener, 20);
    printf("HTTP Prethreading Server running on port 8080 với %d threads...\n", THREAD_POOL_SIZE);
    pthread_t tids[THREAD_POOL_SIZE];
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&tids[i], NULL, worker_thread, id);
    }

    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        pthread_join(tids[i], NULL);
    }

    close(listener);
    return 0;
}