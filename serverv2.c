#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/sctp.h>
#include <sodium.h> // Added

static const unsigned char KEY[crypto_secretbox_KEYBYTES] = "my_32_byte_key_____________!";

int recv_and_decrypt(int sockfd, char *out_msg, int out_max) {
    unsigned char in_buf[1024];
    int n = recv(sockfd, in_buf, sizeof(in_buf), 0);
    if (n < 0) return -1;
    if (n < crypto_secretbox_NONCEBYTES + crypto_secretbox_MACBYTES) {
        fprintf(stderr, "Packet too short\n"); return -1;
    }

    // Decrypt + verify authentication tag
    int plain_len = n - crypto_secretbox_NONCEBYTES - crypto_secretbox_MACBYTES;
    if (crypto_secretbox_open_easy(
            (unsigned char *)out_msg,
            in_buf + crypto_secretbox_NONCEBYTES,
            n - crypto_secretbox_NONCEBYTES,
            in_buf, KEY) != 0) {
        fprintf(stderr, "Decryption failed: wrong key or tampered data\n");
        return -1;
    }
    return plain_len;
}

int main()
{
    if (sodium_init() < 0) { perror("sodium_init"); exit(1); }

    int sockfd, connfd;
    struct sockaddr_in servaddr;
    char buffer[1024];

    sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);
    if (sockfd < 0) { perror("socket"); exit(1); }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(9595);

    if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind"); exit(1);
    }
    if (listen(sockfd, 5) < 0) { perror("listen"); exit(1); }

    printf("Waiting for SCTP connection on port 9595...\n");
    connfd = accept(sockfd, NULL, NULL);
    if (connfd < 0) { perror("accept"); exit(1); }
    printf("Client connected\n");

    int n = recv_and_decrypt(connfd, buffer, sizeof(buffer));
    if (n > 0) {
        buffer[n] = '\0';
        printf("Received: %s\n", buffer);
    }

    close(connfd);
    close(sockfd);
    return 0;
}