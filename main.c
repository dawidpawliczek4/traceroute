// Dawid Pawliczek, 347081
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include "helpers.h"
#include "net.h"
#include <stdbool.h>
#include <time.h>

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <destination>\n", argv[0]);
        return 1;
    }

    struct in_addr dest_check;
    if (inet_pton(AF_INET, argv[1], &dest_check) != 1) {
        fprintf(stderr, "Invalid IP address: %s\n", argv[1]);
        return 1;
    }


    int sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sock < 0) {
        ERROR("socket error in main");
    }

    bool reached_destination = false;
    uint16_t my_id = getpid() & 0xFFFF;

    for (int ttl = 1; ttl <= 30 && !reached_destination; ttl++) {

        uint16_t seq = ttl * 3;
        struct timespec send_times[3];

        for (int i = 0; i < 3; i++) {
            clock_gettime(CLOCK_MONOTONIC, &send_times[i]);
            ssize_t sent = send_icmp(sock, argv[1], ttl, seq + i);
            if (sent < 0) {
                ERROR("sendto error in main");
            }
        }

        uint8_t received_reply_cnt = 0;
        uint16_t cumulated_rtt = 0;
        struct timespec deadline;
        clock_gettime(CLOCK_MONOTONIC, &deadline);
        deadline.tv_sec += 1;  // 1000ms timeout for all 3 replies

        struct in_addr seen[3];

        printf("%d. ", ttl);

        while (received_reply_cnt < 3) {

            uint8_t buffer[1024];

            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            int remaining = (deadline.tv_sec - now.tv_sec) * 1000 + (deadline.tv_nsec - now.tv_nsec) / 1000000;
            if (remaining <= 0) {
                break; // timeout
            }

            ssize_t received = receive_icmp(sock, buffer, sizeof(buffer), NULL, remaining);
            if (received <= 0) {
                break; // timeout or error
            }


            struct ip *ip_hdr = (struct ip *)buffer;
            struct icmp *icmp_hdr = (struct icmp *)(buffer + ip_hdr->ip_hl * 4);

            uint16_t received_id;
            uint16_t received_seq;

            if (icmp_hdr->icmp_type == ICMP_ECHOREPLY) {
                received_id  = icmp_hdr->icmp_id;
                received_seq = icmp_hdr->icmp_seq;
            } else if (icmp_hdr->icmp_type == ICMP_TIMXCEED) {
                struct ip   *orig_ip   = (struct ip *)((uint8_t *)icmp_hdr + 8);
                struct icmp *orig_icmp = (struct icmp *)((uint8_t *)orig_ip + orig_ip->ip_hl * 4);
                received_id  = orig_icmp->icmp_id;
                received_seq = orig_icmp->icmp_seq;
            } else {
                continue; // not our packet
            }

            if (received_id != my_id || received_seq < seq || received_seq >= seq + 3) {
                continue; // not our packet
            }

            int idx = received_seq - seq;
            struct timespec recv_time;
            clock_gettime(CLOCK_MONOTONIC, &recv_time);
            uint16_t rtt = (recv_time.tv_sec - send_times[idx].tv_sec) * 1000
                         + (recv_time.tv_nsec - send_times[idx].tv_nsec) / 1000000;
            cumulated_rtt += rtt;

            bool already_seen = false;
            for (int j = 0; j < received_reply_cnt; j++) {
                if (seen[j].s_addr == ip_hdr->ip_src.s_addr) {
                    already_seen = true;
                    break;
                }
            }
            if (!already_seen) {
                seen[received_reply_cnt] = ip_hdr->ip_src;
                char sender_ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &ip_hdr->ip_src, sender_ip, sizeof(sender_ip));
                printf("%s ", sender_ip);
            }

            received_reply_cnt++;

            if (icmp_hdr->icmp_type == ICMP_ECHOREPLY) {
                reached_destination = true;
            }
        }

        if (received_reply_cnt == 0) {
            printf("*");
        } else if (received_reply_cnt == 3) {
            printf("%dms", cumulated_rtt / 3);
        } else {
            printf("???");
        }

        printf("\n");
    }

    return 0;
}