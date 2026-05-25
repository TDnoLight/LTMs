#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

void *handle_telnet_client(void *arg) {
    int cli_sock = *(int *)arg;
    free(arg);
    char buf[1024];
    int nbytes;

    char *welcome = "Welcome to Telnet Server. Enter commands:\n";
    send(cli_sock, welcome, strlen(welcome), 0);

    while ((nbytes = recv(cli_sock, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[nbytes] = '\0';
        buf[strcspn(buf, "\r\n")] = 0;

        if (strcmp(buf, "exit") == 0) break;
        FILE *fp = popen(buf, "r");
        if (fp == NULL) {
            char *err = "Failed to run command.\n";
            send(cli_sock, err, strlen(err), 0);
            continue;
        }

        char response[4096] = "";
        char line[256];
        while (fgets(line, sizeof(line), fp) != NULL) {
            strcat(response, line);
        }
        pclose(fp);

        if (strlen(response) == 0) {
            send(cli_sock, "Command executed (No output).\n", 30, 0);
        } else {
            send(cli_sock, response, strlen(response), 0);
        }
    }

    close(cli_sock);
    return NULL;
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in server_addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(9999) };
    
    bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);
    printf("Telnet Server running on port 9999...\n");

    while (1) {
        int *cli_sock = malloc(sizeof(int));
        *cli_sock = accept(server_sock, NULL, NULL);
        
        pthread_t tid;
        pthread_create(&tid, NULL, handle_telnet_client, cli_sock);
        pthread_detach(tid);
    }
    return 0;
}