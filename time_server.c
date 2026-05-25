#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

void *handle_time_client(void *arg) {
    int cli_sock = *(int *)arg;
    free(arg);
    char buf[256];
    
    int nbytes = recv(cli_sock, buf, sizeof(buf) - 1, 0);
    if (nbytes > 0) {
        buf[nbytes] = '\0';
        
        time_t rawtime;
        struct tm *timeinfo;
        time(&rawtime);
        timeinfo = localtime(&rawtime);

        char time_str[64];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S\n", timeinfo);
        send(cli_sock, time_str, strlen(time_str), 0);
    }

    close(cli_sock);
    return NULL;
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(7777) };
    
    bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);
    printf("Time Server running on port 7777...\n");

    while (1) {
        int *cli_sock = malloc(sizeof(int));
        *cli_sock = accept(server_sock, NULL, NULL);

        pthread_t tid;
        pthread_create(&tid, NULL, handle_time_client, cli_sock);
        pthread_detach(tid);
    }
    return 0;
}