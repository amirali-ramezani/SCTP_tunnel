#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/sctp.h>

// --- ADDED: XOR Transform Function ---
void xor_transform(char *buf, int len) {
    for (int i = 0; i < len; i++) {
        buf[i] ^= 0x5A; // Change 0x5A to any 1-byte key
    }
}
// -------------------------------------

int main()
{
    int sockfd;
    struct sockaddr_in servaddr;

    char msg[] = "hello";

    sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);

    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }

    memset(&servaddr, 0, sizeof(servaddr));

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(9595);

    if (inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr) != 1) {
        perror("inet_pton");
        exit(1);
    }

    if (connect(sockfd,
                (struct sockaddr *)&servaddr,
                sizeof(servaddr)) < 0) {
        perror("connect");
        exit(1);
    }

    printf("Connected\n");

    // ADDED: Obfuscate payload before sending
    xor_transform(msg, strlen(msg));

    int n = send(sockfd, msg, strlen(msg), 0);

    if (n < 0) {
        perror("send");
        exit(1);
    }

    printf("Sent %d bytes\n", n);

    sleep(1);

    close(sockfd);

    return 0;
}