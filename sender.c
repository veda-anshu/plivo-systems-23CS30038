/* FRACTIONAL DUPLICATION SENDER
 *
 * Strategy:
 *   - Receive 164-byte frames (4B seq + 160B payload) from harness on port 47010
 *   - Forward each frame immediately to relay (47001) without modifying the format.
 *   - To evade burst loss while keeping overhead < 2.0x, we duplicate 93.3% of frames
 *     (all except those where seq % 15 == 0) and send the duplicate exactly 12ms later.
 *   - 12ms delay escapes short network bursts, allowing much lower playout delay.
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <time.h>
#include <stdint.h>

#define HARNESS_PKT   164   /* 4-byte seq + 160-byte payload */
#define DELAY_MS      12    /* time to wait before sending duplicate */

uint64_t now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000ULL;
}

int main(void) {
    /* Socket to receive frames from harness source (port 47010) */
    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47010);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0) {
        perror("bind 47010");
        return 1;
    }

    /* Socket to send to relay (port 47001) */
    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in relay = {0};
    relay.sin_family = AF_INET;
    relay.sin_port = htons(47001);
    relay.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char recv_buf[2048];

    int has_delayed = 0;
    unsigned char delayed_pkt[HARNESS_PKT];
    uint64_t delayed_send_time_us = 0;

    struct pollfd fds[1];
    fds[0].fd = in_fd;
    fds[0].events = POLLIN;

    for (;;) {
        int timeout_ms = -1;
        if (has_delayed) {
            uint64_t t_now = now_us();
            if (t_now >= delayed_send_time_us) {
                timeout_ms = 0;
            } else {
                timeout_ms = (delayed_send_time_us - t_now) / 1000;
            }
        }

        int p = poll(fds, 1, timeout_ms);
        if (p < 0) continue;

        /* If it's time to send the delayed packet */
        if (has_delayed && now_us() >= delayed_send_time_us) {
            sendto(out_fd, delayed_pkt, HARNESS_PKT, 0,
                   (struct sockaddr *)&relay, sizeof relay);
            has_delayed = 0;
        }

        /* If there's a new packet from the harness */
        if (fds[0].revents & POLLIN) {
            ssize_t n = recvfrom(in_fd, recv_buf, sizeof recv_buf, 0, NULL, NULL);
            if (n < HARNESS_PKT) continue;

            /* Send the packet immediately */
            sendto(out_fd, recv_buf, HARNESS_PKT, 0,
                   (struct sockaddr *)&relay, sizeof relay);

            uint32_t seq_net;
            memcpy(&seq_net, recv_buf, 4);
            uint32_t seq = ntohl(seq_net);

            /* Fractional duplication: schedule duplicate for 14 out of 15 frames */
            if (seq % 15 != 0) {
                memcpy(delayed_pkt, recv_buf, HARNESS_PKT);
                delayed_send_time_us = now_us() + DELAY_MS * 1000ULL;
                has_delayed = 1;
            }
        }
    }
    return 0;
}
