#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <signal.h>

#define PORT 8080
#define DIR_PATH "./shared_files"

void sigchld_handler(int s) {
    while(waitpid(-1, NULL, WNOHANG) > 0);
}

void handle_client(int client_fd) {
    char buffer[1024];
    DIR *d = opendir(DIR_PATH);
    struct dirent *dir;
    char file_list[4096] = "";
    int file_count = 0;

    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (strcmp(dir->d_name, ".") != 0 && strcmp(dir->d_name, "..") != 0) {
                strcat(file_list, dir->d_name);
                strcat(file_list, "\r\n");
                file_count++;
            }
        }
        closedir(d);
    }

    if (file_count == 0) {
        char *err_msg = "ERROR No files to download\r\n";
        send(client_fd, err_msg, strlen(err_msg), 0);
        close(client_fd);
        exit(0);
    }

    char header[256];
    sprintf(header, "OK %d\r\n", file_count);
    send(client_fd, header, strlen(header), 0);
    
    strcat(file_list, "\r\n"); 
    send(client_fd, file_list, strlen(file_list), 0);

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        int bytes_received = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) break;
        buffer[strcspn(buffer, "\r\n")] = 0;
        char full_path[2048];
        snprintf(full_path, sizeof(full_path), "%s/%s", DIR_PATH, buffer);

        struct stat st;
        if (stat(full_path, &st) == 0 && S_ISREG(st.st_mode)) {
            long file_size = st.st_size;
            char res_header[256];
            sprintf(res_header, "OK %ld\r\n", file_size);
            send(client_fd, res_header, strlen(res_header), 0);

            FILE *fp = fopen(full_path, "rb");
            if (fp) {
                int bytes_read;
                while ((bytes_read = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
                    send(client_fd, buffer, bytes_read, 0);
                }
                fclose(fp);
            }
            break; 
        } else {
            char *err_file = "ERROR File not found. Please enter again\r\n";
            send(client_fd, err_file, strlen(err_file), 0);
        }
    }

    close(client_fd);
    exit(0);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &sa, NULL);
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket creation failed");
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

    printf("File Server (Multi-process) dang chay o cong %d...\n", PORT);

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;
        if (fork() == 0) {
            close(server_fd); 
            handle_client(client_fd);
        }
        close(client_fd); 
    }

    close(server_fd);
    return 0;
}