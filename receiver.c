/* FRACTIONAL DUPLICATION RECEIVER — Jitter buffer
 *
 * Wire format from sender: [4B seq BE][160B payload] = 164 bytes
 * Output to player:        [4B seq BE][160B payload] = 164 bytes
 */
#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define PAYLOAD_BYTES 160
#define HARNESS_PKT   164
#define MAX_FRAMES    4096
/* Send frame this many seconds BEFORE its playout deadline.
 * This compensates for OS scheduling jitter and sendto latency. */
#define EARLY_SEND_S  0.005

typedef struct {
    int received;
    int played;
    unsigned char payload[PAYLOAD_BYTES];
} FrameSlot;

static FrameSlot frames[MAX_FRAMES];

static double get_time(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* Send a frame to the harness player immediately */
static void play_frame(int out_fd, struct sockaddr_in *player,
                       unsigned char *send_buf, int seq) {
    uint32_t seq_net = htonl(seq);
    memcpy(send_buf, &seq_net, 4);
    memcpy(send_buf + 4, frames[seq].payload, PAYLOAD_BYTES);
    sendto(out_fd, send_buf, HARNESS_PKT, 0,
           (struct sockaddr *)player, sizeof(*player));
    frames[seq].played = 1;
}

int main(void) {
    const char *t0_str = getenv("T0");
    const char *dur_str = getenv("DURATION_S");
    const char *delay_str = getenv("DELAY_MS");
    if (!t0_str || !dur_str || !delay_str) {
        fprintf(stderr, "receiver: missing env vars\n");
        return 1;
    }
    double t0 = atof(t0_str);
    double duration = atof(dur_str);
    double delay_ms = atof(delay_str);
    int n_frames = (int)(duration * 1000.0 / 20.0);
    if (n_frames > MAX_FRAMES) n_frames = MAX_FRAMES;

    memset(frames, 0, sizeof(frames));

    int in_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in in_addr = {0};
    in_addr.sin_family = AF_INET;
    in_addr.sin_port = htons(47002);
    in_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(in_fd, (struct sockaddr *)&in_addr, sizeof in_addr) < 0) {
        perror("bind 47002");
        return 1;
    }

    int out_fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in player = {0};
    player.sin_family = AF_INET;
    player.sin_port = htons(47020);
    player.sin_addr.s_addr = inet_addr("127.0.0.1");

    unsigned char recv_buf[2048];
    unsigned char send_buf[HARNESS_PKT];
    int next_play = 0;

    struct pollfd pfd;
    pfd.fd = in_fd;
    pfd.events = POLLIN;

    double end_time = t0 + delay_ms / 1000.0 + (n_frames - 1) * 0.020 + 1.0;

    /* Wait until slightly before first playout time */
    double first_play = t0 + delay_ms / 1000.0 - EARLY_SEND_S;
    while (get_time() < first_play) {
        /* Keep receiving packets while waiting */
        int ret = poll(&pfd, 1, 1);
        if (ret > 0 && (pfd.revents & POLLIN)) {
            for (;;) {
                ssize_t n = recvfrom(in_fd, recv_buf, sizeof recv_buf,
                                     MSG_DONTWAIT, NULL, NULL);
                if (n < HARNESS_PKT) break;

                uint32_t seq_net;
                memcpy(&seq_net, recv_buf, 4);
                uint32_t seq = ntohl(seq_net);
                unsigned char *payload = recv_buf + 4;

                if (seq < (uint32_t)n_frames && !frames[seq].received) {
                    memcpy(frames[seq].payload, payload, PAYLOAD_BYTES);
                    frames[seq].received = 1;
                }
            }
        }
    }

    while (get_time() < end_time) {
        double now = get_time();
        int timeout_ms = 1;

        if (next_play < n_frames) {
            /* Target: send EARLY_SEND_S before the actual deadline */
            double target_play = t0 + delay_ms / 1000.0 + next_play * 0.020 - EARLY_SEND_S;
            double wait = target_play - now;
            if (wait > 0) {
                timeout_ms = (int)(wait * 1000);
                if (timeout_ms < 1) timeout_ms = 1;
                if (timeout_ms > 2) timeout_ms = 2;
            } else {
                timeout_ms = 0;
            }
        }

        int ret = poll(&pfd, 1, timeout_ms);
        if (ret > 0 && (pfd.revents & POLLIN)) {
            for (;;) {
                ssize_t n = recvfrom(in_fd, recv_buf, sizeof recv_buf,
                                     MSG_DONTWAIT, NULL, NULL);
                if (n < HARNESS_PKT) break;

                uint32_t seq_net;
                memcpy(&seq_net, recv_buf, 4);
                uint32_t seq = ntohl(seq_net);
                unsigned char *payload = recv_buf + 4;

                if (seq < (uint32_t)n_frames && !frames[seq].received) {
                    memcpy(frames[seq].payload, payload, PAYLOAD_BYTES);
                    frames[seq].received = 1;
                }

                /* If this frame was received AFTER its playout time passed
                 * but BEFORE the deadline, send it immediately */
                if (seq < (uint32_t)n_frames && frames[seq].received &&
                    !frames[seq].played && (int)seq >= next_play) {
                    double deadline = t0 + delay_ms / 1000.0 + seq * 0.020;
                    if (get_time() < deadline) {
                        play_frame(out_fd, &player, send_buf, seq);
                    }
                }
            }
        }

        /* Scheduled playout: send frames whose target time has arrived */
        now = get_time();
        while (next_play < n_frames) {
            double target_play = t0 + delay_ms / 1000.0 + next_play * 0.020 - EARLY_SEND_S;
            if (now < target_play) break;

            if (frames[next_play].received && !frames[next_play].played) {
                play_frame(out_fd, &player, send_buf, next_play);
            }
            next_play++;
        }
    }

    return 0;
}
