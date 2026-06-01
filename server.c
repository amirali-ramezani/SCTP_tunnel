#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/sctp.h>

// --- ADDED: XOR Transform Function ---
void xor_transform(char *buf, int len) {
    for (int i = 0; i < len; i++) {
        buf[i] ^= 0x5A; // Must match client key
    }
}
// -------------------------------------

int main()
{
    int sockfd, connfd;
    struct sockaddr_in servaddr;
    char buffer[1024];
    int n;

    sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);

    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(9595);

    if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(sockfd, 5) < 0) {
        perror("listen");
        exit(1);
    }

    printf("Waiting for SCTP connection on port 9595...\n");

    connfd = accept(sockfd, NULL, NULL);

    if (connfd < 0) {
        perror("accept");
        exit(1);
    }

    printf("Client connected\n");

    memset(buffer, 0, sizeof(buffer));

    n = recv(connfd, buffer, sizeof(buffer) - 1, 0);

    if (n < 0) {
        perror("recv");
        exit(1);
    }

    // ADDED: De-obfuscate payload after receiving
    xor_transform(buffer, n);
    buffer[n] = '\0'; // Re-terminate string after decryption

    printf("Received: %s\n", buffer);

    close(connfd);
    close(sockfd);

    return 0;
}

