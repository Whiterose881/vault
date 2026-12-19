 
#ifndef VAULTGATE_H
#define VAULTGATE_H

#define _GNU_SOURCE

#include <arpa/inet.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#define GG_SEQ_LEN 4

typedef struct {
    char bind_ip[INET_ADDRSTRLEN];
    int  window_base;    /* first UDP port watched                 */
    int  window_size;    /* how many UDP ports watched             */
    int  hidden_port;    /* TCP door opened after a good knock     */
    int  open_seconds;   /* how long the door stays open           */
    int  seq_timeout;    /* seconds allowed for the full sequence  */
} gg_config_t;

/* util.c */
void gg_log(const char *fmt, ...);
int  gg_config_load(const char *path, gg_config_t *cfg);

/* seq.c - provisioned at build time, not in config/docs */
const unsigned short *gg_seq(void);

#endif /* VAULTGATE_H */
