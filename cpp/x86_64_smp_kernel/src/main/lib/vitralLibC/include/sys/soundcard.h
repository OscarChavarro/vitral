#ifndef __SYS_SOUNDCARD__
#define __SYS_SOUNDCARD__
#include <sys/ioctl.h>
#define SNDCTL_DSP_RESET 0x5000UL
#define SNDCTL_DSP_SPEED 0xC0045002UL
#define SNDCTL_DSP_SETFMT 0xC0045005UL
#define SNDCTL_DSP_CHANNELS 0xC0045006UL
#define SNDCTL_DSP_SETFRAGMENT 0xC004500AUL
#define SNDCTL_DSP_GETFMTS 0x8004500BUL
#define SNDCTL_DSP_GETOSPACE 0x8010500CUL
#define SNDCTL_DSP_GETODELAY 0x80045017UL
#define AFMT_S16_LE 0x10
#define AFMT_S16_NE AFMT_S16_LE
typedef struct audio_buf_info {
    int fragments;
    int fragstotal;
    int fragsize;
    int bytes;
} audio_buf_info;
#endif
