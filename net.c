// Dawid Pawliczek, 347081
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <poll.h>
#include "net.h"


uint16_t checksum(const void *buff, int length)
{
    const u_int16_t* ptr = buff;
    u_int32_t sum = 0;
    assert (length % 2 == 0);
    for (; length > 0; length -= 2)
        sum += *ptr++;
    sum = (sum >> 16U) + (sum & 0xffffU);
    return ~(sum + (sum >> 16U));
}


void build_icmp_echo(struct icmp* pkt, uint16_t seq) {
    memset(pkt, 0, sizeof(*pkt));

    pkt->icmp_type = ICMP_ECHO;
    pkt->icmp_code = 0;
    pkt->icmp_id = getpid() & 0xFFFF;
    pkt->icmp_seq = seq;
    pkt->icmp_cksum = 0;
    pkt->icmp_cksum = checksum(pkt, sizeof(*pkt));
}


ssize_t send_icmp(int sock, const char* dest_str, int ttl, uint16_t seq) {

    struct sockaddr_in dest;
    memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    inet_pton(AF_INET, dest_str, &dest.sin_addr);

    struct icmp pkt;
    build_icmp_echo(&pkt, seq);

    if (setsockopt(sock, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) < 0) {
        return -1; // error setting TTL
    }

    ssize_t sent = sendto(sock, &pkt, sizeof(pkt), 0, (struct sockaddr *)&dest, sizeof(dest));
    return sent;
}

ssize_t receive_icmp(int sock, uint8_t* buffer, size_t buffer_size, struct sockaddr_in* sender, int timeout_ms) {

    struct pollfd pfd;
    pfd.fd = sock;
    pfd.events = POLLIN;

    int poll_result = poll(&pfd, 1, timeout_ms);
    if (poll_result <= 0) {
        return -1; // timeout or error
    }

    ssize_t received = recvfrom(sock, buffer, buffer_size, 0, (struct sockaddr*)sender, NULL);
    return received;
}
