#ifndef __AUDIO_IOCTL__
#define __AUDIO_IOCTL__
#include <stdint.h>

// The requests of /dev/dsp: those of OSS, with the numbers of <sys/soundcard.h>.
class AudioIoctl {
public:
    static constexpr uint64_t RESET = 0x5000;
    static constexpr uint64_t SET_RATE = 0xC0045002;
    static constexpr uint64_t SET_FORMAT = 0xC0045005;
    static constexpr uint64_t SET_CHANNELS = 0xC0045006;
    static constexpr uint64_t SET_FRAGMENT = 0xC004500A;
    static constexpr uint64_t GET_FORMATS = 0x8004500B;
    static constexpr uint64_t GET_SPACE = 0x8010500C;
    static constexpr uint64_t GET_DELAY = 0x80045017;

    static constexpr int FORMAT_S16_LE = 0x10;

    class Space {
    public:
        int32_t fragments;
        int32_t fragmentsTotal;
        int32_t fragmentBytes;
        int32_t bytes;
    };
    static_assert(sizeof(Space) == 16, "GET_SPACE holds the size of its argument");
};

#endif
