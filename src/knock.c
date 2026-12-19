 
#define _GNU_SOURCE
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s <host> <port> [port ...]\n", argv[0]);
        return 2;
    }
    const char *host = argv[1];
    for (int i = 2; i < argc; i++) {
        struct addrinfo hints, *res = NULL;
        memset(&hints, 0, sizeof hints);
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_DGRAM;
        int gai = getaddrinfo(host, argv[i], &hints, &res);
        if (gai != 0) {
            fprintf(stderr, "[knock] %s: %s\n", argv[i], gai_strerror(gai));
            continue;
        }
        int s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (s < 0) {
            perror("socket");
            freeaddrinfo(res);
            continue;
        }
        ssize_t n = sendto(s, "knock", 5, 0, res->ai_addr, res->ai_addrlen);
        printf("[knock] %-4s %s:%s\n", n == 5 ? "sent" : "fail", host, argv[i]);
        close(s);
        freeaddrinfo(res);
        usleep(300 * 1000); /* gates hate rapid fire */
    }
    printf("[knock] done.\n");
    return 0;
}
