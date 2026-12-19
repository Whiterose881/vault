 
#include "vaultgate.h"

#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t stop_flag = 0;
static void on_sig(int s) { (void)s; stop_flag = 1; }

static void send_welcome(int c)
{
    char body[1536] = {0};
    FILE *f = fopen("next_stage.txt", "r");
    if (f) {
        size_t n = fread(body, 1, sizeof body - 1, f);
        (void)n;
        fclose(f);
    }
    dprintf(c,
        "=== vaultgate: sequence accepted, door open ===\n\n%s\n"
        "------------------------------------------------\n"
        "(this window closes by itself; the gate re-arms.)\n",
        body[0] ? body :
        "good knock.\nnothing else lives here.\n");
}

static void open_gate(const gg_config_t *cfg, const struct in_addr *ip)
{
    gg_log("[gate] sequence complete - door OPEN on tcp/%d for %ds",
           cfg->hidden_port, cfg->open_seconds);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        return;
    }
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)cfg->hidden_port);
    a.sin_addr = *ip;
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0 || listen(s, 4) < 0) {
        perror("bind/listen");
        close(s);
        return;
    }
    time_t deadline = time(NULL) + cfg->open_seconds;
    while (!stop_flag && time(NULL) < deadline) {
        fd_set r;
        FD_ZERO(&r);
        FD_SET(s, &r);
        struct timeval tv = {1, 0};
        if (select(s + 1, &r, NULL, NULL, &tv) <= 0)
            continue;
        int c = accept(s, NULL, NULL);
        if (c < 0)
            continue;
        send_welcome(c);
        close(c);
    }
    close(s);
    gg_log("[gate] window closed - gate re-armed");
}

static void usage(const char *argv0)
{
    fprintf(stderr,
            "usage: %s [-c config] [bind_ip]\n"
            "  -c path    config file (default config/vaultgate.conf)\n",
            argv0);
}

int main(int argc, char **argv)
{
    const char *conf_path = "config/vaultgate.conf";
    const char *bind_override = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            conf_path = argv[++i];
        } else if (strcmp(argv[i], "-h") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            bind_override = argv[i];
        }
    }

    gg_config_t cfg;
    if (gg_config_load(conf_path, &cfg) != 0)
        gg_log("[boot] config %s not found - built-in staging defaults",
               conf_path);
    if (bind_override)
        snprintf(cfg.bind_ip, sizeof cfg.bind_ip, "%s", bind_override);

    struct in_addr bind_addr;
    if (inet_pton(AF_INET, cfg.bind_ip, &bind_addr) != 1) {
        usage(argv[0]);
        fprintf(stderr, "bad bind ip: %s (dotted ipv4 only)\n", cfg.bind_ip);
        return 2;
    }

    const unsigned short *seq = gg_seq();

    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

    int *fds = calloc((size_t)cfg.window_size, sizeof *fds);
    if (!fds) {
        perror("calloc");
        return 1;
    }

    fd_set master;
    FD_ZERO(&master);
    int maxfd = -1;
    for (int i = 0; i < cfg.window_size; i++) {
        fds[i] = socket(AF_INET, SOCK_DGRAM, 0);
        if (fds[i] < 0) {
            perror("socket");
            return 1;
        }
        int one = 1;
        setsockopt(fds[i], SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        struct sockaddr_in a;
        memset(&a, 0, sizeof a);
        a.sin_family = AF_INET;
        a.sin_port = htons((unsigned short)(cfg.window_base + i));
        a.sin_addr = bind_addr;
        if (bind(fds[i], (struct sockaddr *)&a, sizeof a) < 0) {
            perror("bind (udp window)");
            return 1;
        }
        FD_SET(fds[i], &master);
        if (fds[i] > maxfd)
            maxfd = fds[i];
    }

    gg_log("vaultgate 0.3 watching udp/%d-%d on %s",
           cfg.window_base, cfg.window_base + cfg.window_size - 1,
           cfg.bind_ip);

    int step = 0;
    time_t seq_start = 0;

    while (!stop_flag) {
        if (step > 0 && time(NULL) - seq_start > cfg.seq_timeout) {
            gg_log("[knock] sequence timed out, progress reset");
            step = 0;
            seq_start = 0;
        }
        fd_set r = master;
        struct timeval tv = {1, 0};
        int rc = select(maxfd + 1, &r, NULL, NULL, &tv);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }
        for (int i = 0; i < cfg.window_size; i++) {
            if (!FD_ISSET(fds[i], &r))
                continue;
            unsigned port = (unsigned)(cfg.window_base + i);
            char buf[16];
            struct sockaddr_in who;
            socklen_t wholen = sizeof who;
            recvfrom(fds[i], buf, sizeof buf, 0,
                     (struct sockaddr *)&who, &wholen);
            char ip[INET_ADDRSTRLEN] = "?";
            inet_ntop(AF_INET, &who.sin_addr, ip, sizeof ip);

            if (port == seq[step]) {
                if (step == 0)
                    seq_start = time(NULL);
                step++;
                gg_log("[knock] %u from %s  (%d/%d)",
                       port, ip, step, GG_SEQ_LEN);
                if (step == GG_SEQ_LEN) {
                    open_gate(&cfg, &bind_addr);
                    step = 0;
                    seq_start = 0;
                }
            } else {
                if (step > 0)
                    gg_log("[knock] wrong port %u from %s - broken, reset",
                           port, ip);
                step = 0;
                seq_start = 0;
            }
        }
    }

    gg_log("shutting down");
    free(fds);
    return 0;
}
