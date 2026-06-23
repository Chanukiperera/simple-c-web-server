#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 4096  // buffer for file transfer

// Determine Content-Type based on file extension
const char* get_content_type(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return "text/plain";

    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".gif") == 0) return "image/gif";

    return "application/octet-stream"; // default
}

// Send 404 Not Found page
void send_404(int client_sock) {
    FILE *fp = fopen("error.html", "rb");
    char buffer[BUFFER_SIZE];

    if (fp == NULL) {
        // If error.html is missing, send a simple inline 404
        char response[] =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Type: text/html\r\n"
            "Connection: close\r\n\r\n"
            "<html><body><h1>404 Not Found</h1><p>Page not found.</p></body></html>";
        write(client_sock, response, strlen(response));
        return;
    }

    // Send HTTP header
    sprintf(buffer, "HTTP/1.1 404 Not Found\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n");
    write(client_sock, buffer, strlen(buffer));

    // Send file content
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        write(client_sock, buffer, n);
    }

    fclose(fp);
}

// Send a file to client
void send_file(int client_sock, const char *filename) {
    FILE *fp = fopen(filename, "rb");
    char buffer[BUFFER_SIZE];

    if (fp == NULL) {
        send_404(client_sock);
        return;
    }

    // Send HTTP header
    sprintf(buffer, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nConnection: close\r\n\r\n",
            get_content_type(filename));
    write(client_sock, buffer, strlen(buffer));

    // Send file content
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        write(client_sock, buffer, n);
    }

    fclose(fp);
}

int main() {
    int server_fd, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];

    // Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    // Bind socket
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // Listen
    if (listen(server_fd, 5) < 0) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server running at http://localhost:%d\n", PORT);

    while (1) {
        client_sock = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
        if (client_sock < 0) {
            perror("accept failed");
            continue;
        }

        // Read request
        int bytes_read = read(client_sock, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';

            // Parse GET request
            char method[16], path[256];
            sscanf(buffer, "%s %s", method, path);

            // Default to index.html if path is "/"
            if (strcmp(path, "/") == 0) {
                strcpy(path, "/index.html");
            }

            // Remove leading '/'
            char *filename = path + 1;

            send_file(client_sock, filename);
        }

        close(client_sock);
    }

    close(server_fd);
    return 0;
}

