// Dawid Pawliczek, 347081
#ifndef NET_H
#define NET_H

#include <stdint.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>

uint16_t checksum(const void *buff, int length);

void build_icmp_echo(struct icmp* pkt, uint16_t seq);

ssize_t send_icmp(int sock, const char* dest_str, int ttl, uint16_t seq);

ssize_t receive_icmp(int sock, uint8_t* buffer, size_t buffer_size, struct sockaddr_in* sender, int timeout_ms);

#endif
