#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sendfile.h>
#include <arpa/inet.h>
#include <sys/socket.h>

struct sockaddr_storage addr = {0};
socklen_t addr_len = 0;
char request[1024];

int PORT; 


int ipv4(int PORT){

    int ipv4s = socket(AF_INET, SOCK_STREAM, 0);
    if (ipv4s < 0) {
    perror("socket");
    return -1;
    }

    struct sockaddr_in *a4 = (struct sockaddr_in *)&addr;
    memset(a4, 0, sizeof(*a4));
    a4->sin_family = AF_INET;
    a4->sin_port = htons((uint16_t)PORT);
    a4->sin_addr.s_addr = INADDR_ANY;
    addr_len = sizeof(*a4);
    return ipv4s;

}

int ipv6(int PORT){

    int ipv6s = socket(AF_INET6, SOCK_STREAM, 0);
    if (ipv6s < 0) {
    perror("socket");
    return -1;
    }
    struct sockaddr_in6 *a6 = (struct sockaddr_in6 *)&addr;
    memset(a6, 0, sizeof(*a6));
    a6->sin6_family = AF_INET6;
    a6->sin6_port = htons((uint16_t)PORT);
    a6->sin6_addr = in6addr_any;
    addr_len = sizeof(*a6);

    return ipv6s;

}

int binds(int sock) {
    int bb = bind(sock, (struct sockaddr *)&addr, addr_len);
    if (bb < 0) {
        perror("bind");
        return -1;
    }
    return bb;
}

int lisen(int sock) {
    if (listen(sock, 10) < 0) {
        perror("listen");
        return -1;
    }

    int ll = accept(sock, NULL, NULL);
    if (ll < 0) {
        perror("accept");
        return -1;
    }

    return ll;
}

int requests(char *req_buf, size_t buf_size, int client_fd) {
    if (buf_size == 0) {
        return -1;
    }

    ssize_t n = recv(client_fd, req_buf, buf_size - 1, 0);
    if (n < 0) {
        perror("recv");
        return -1;
    }
    if (n == 0) {
        req_buf[0] = '\0';
        return 0;
    }

    req_buf[n] = '\0';
    return (int)n;
}
int file(const char *req_buf, int client_fd) {
    char target[256];
    if (sscanf(req_buf, "GET %255s", target) != 1) {
        return -1;
    }

    const char *rel_path = (target[0] == '/') ? target + 1 : target;
    if (rel_path[0] == '\0') {
        rel_path = "index.html";
    }

    int fd = open(rel_path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        perror("fstat");
        close(fd);
        return -1;
    }

    char header[256];
    int hlen = snprintf(header, sizeof(header),
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Length: %lld\r\n"
                        "Connection: close\r\n\r\n",
                        (long long)st.st_size);
    if (hlen > 0) {
        send(client_fd, header, (size_t)hlen, 0);
    }

    off_t offset = 0;
    while (offset < st.st_size) {
        ssize_t sent = sendfile(client_fd, fd, &offset, (size_t)(st.st_size - offset));
        if (sent <= 0) {
            perror("sendfile");
            close(fd);
            return -1;
        }
    }

    close(fd);
    return 0;
}


int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <ipv4|ipv6> <ignored> <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[3]);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "Invalid port: %s\n", argv[3]);
        return 1;
    }

    int sock = -1;
    if (strcmp(argv[1], "ipv6") == 0) {
        sock = ipv6(port);
    } else if (strcmp(argv[1], "ipv4") == 0) {
        sock = ipv4(port);
    } else {
        printf("plsss select ipv4 or ipv6\n");
        return 1;
    }

    if (sock < 0) {
        return 1;
    }

    if (binds(sock) < 0) {
        close(sock);
        return 1;
    }

    for (;;) {
        int client_fd = lisen(sock);
        if (client_fd < 0) {
            break;
        }

        int bytes_read = requests(request, sizeof(request), client_fd);
        if (bytes_read > 0) {
            file(request, client_fd);
        }

        close(client_fd);
    }

    close(sock);
    return 0;
}