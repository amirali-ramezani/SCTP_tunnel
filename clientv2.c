// client_lib.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/sctp.h>
#include <sodium.h>

static const unsigned char KEY[crypto_secretbox_KEYBYTES] = "my_32_byte_key_____________!";

void encrypt_and_send(int sockfd, const char *msg, int msg_len) {
    unsigned char out_buf[1024];
    randombytes_buf(out_buf, crypto_secretbox_NONCEBYTES);
    
    crypto_secretbox_easy(
        out_buf + crypto_secretbox_NONCEBYTES,
        (const unsigned char *)msg, msg_len,
        out_buf, KEY
    );

    int total_len = crypto_secretbox_NONCEBYTES + msg_len + crypto_secretbox_MACBYTES;
    send(sockfd, out_buf, total_len, 0);
}

// 🔹 Runs automatically when .so is loaded
__attribute__((constructor))
void sctp_tunnel_init(void) {
    if (sodium_init() < 0) return;

    int sockfd;
    struct sockaddr_in servaddr;
    char msg[] = "hello";

    sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP);
    if (sockfd < 0) return;

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(9595);
    if (inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr) != 1) {
        close(sockfd); return;
    }
    if (connect(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        close(sockfd); return;
    }

    encrypt_and_send(sockfd, msg, strlen(msg));
    close(sockfd);
}