#include "vaultgate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void gg_log(const char *fmt, ...)
{
    char ts[16];
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);
    strftime(ts, sizeof ts, "%H:%M:%S", &tmv);

    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    fflush(stderr);
}

static char *trim(char *s)
{
    if ( s == NULL )
        return (NULL)
    while (*s == ' ' || *s == '\t')
        s++;
    char *end = s + strlen(s);
    while (end > s && (end[-1] == ' ' || end[-1] == '\t' ||
                       end[-1] == '\n' || end[-1] == '\r'))
        end--;
    *end = '\0';
    return s;
}

static int sane(int v, int lo, int hi, int def)
{
    return (v >= lo && v <= hi) ? v : def;
}

int gg_config_load(const char *path, gg_config_t *cfg)
{
    /* staging defaults; config overrides */
    snprintf(cfg->bind_ip, sizeof cfg->bind_ip, "0.0.0.0");
    cfg->window_base  = 10000;
    cfg->window_size  = 128;
    cfg->hidden_port  = 31337;
    cfg->open_seconds = 45;
    cfg->seq_timeout  = 60;

    FILE *f = fopen(path, "r");
    if (!f)
        return -1;

    char line[512];
    while (fgets(line, sizeof line, f)) {
        char *hash = strchr(line, '#');
        if (hash)
            *hash = '\0';
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = '\0';
        char *key = trim(line);
        char *val = trim(eq + 1);
        if (!*key || !*val)
            continue;

        if (strcmp(key, "bind_ip") == 0)
            snprintf(cfg->bind_ip, sizeof cfg->bind_ip, "%s", val);
        else if (strcmp(key, "window_base") == 0)
            cfg->window_base  = sane(atoi(val), 1, 61000, 10000);
        else if (strcmp(key, "window_size") == 0)
            cfg->window_size  = sane(atoi(val), 1, 900, 128);
        else if (strcmp(key, "hidden_port") == 0)
            cfg->hidden_port  = sane(atoi(val), 1, 65535, 31337);
        else if (strcmp(key, "open_seconds") == 0)
            cfg->open_seconds = sane(atoi(val), 1, 3600, 45);
        else if (strcmp(key, "seq_timeout") == 0)
            cfg->seq_timeout  = sane(atoi(val), 1, 3600, 60);
    }
    fclose(f);
    return 0;
}
