 
#include "vaultgate.h"

#define GG_KNOCK_KEY 0x5A5A

static const unsigned short seq_enc[GG_SEQ_LEN] = {
    10042 ^ GG_KNOCK_KEY,
    10017 ^ GG_KNOCK_KEY,
    10073 ^ GG_KNOCK_KEY,
    10001 ^ GG_KNOCK_KEY,
};

static unsigned short seq_plain[GG_SEQ_LEN];
static int seq_ready = 0;

const unsigned short *gg_seq(void)
{
    if (!seq_ready) {
        for (int i = 0; i < GG_SEQ_LEN; i++)
            seq_plain[i] = (unsigned short)(seq_enc[i] ^ GG_KNOCK_KEY);
        seq_ready = 1;
    }
    return seq_plain;
}
