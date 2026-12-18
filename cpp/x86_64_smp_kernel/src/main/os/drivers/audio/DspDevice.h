#ifndef __DSP_DEVICE__
#define __DSP_DEVICE__
#include "drivers/audio/SoundCard.h"
#include "drivers/char/CharDevice.h"
#include "lib/vitralKernel/SpinLock.h"

// /dev/dsp: the sound card as a file of samples with the requests of OSS (AudioIoctl). One program opens it at a time.
// It does not block, as every character device: write() takes what fits in the fragments and returns -Err::AGAIN when
// nothing does, and poll() tells when there is room. The format is the one of the cards, 16-bit stereo: a program asks
// for its own and converts its samples to the one it gets.
// What was written goes on playing after the file is closed.
class DspDevice : public CharDevice {
public:
    static bool add(SoundCard *card);

    int64_t open() override;
    void close() override;
    int64_t read(void *, size_t) override { return -Err::INVAL; }
    int64_t write(const void *buffer, size_t count) override;
    bool readable() override { return false; }
    bool writable() override;
    int64_t ioctl(uint64_t request, void *argument) override;

private:
    static constexpr unsigned DEFAULT_RATE = 48000;
    static constexpr unsigned DEFAULT_FRAGMENT_BITS = 11;
    static constexpr unsigned MIN_FRAGMENT_BITS = 8;
    static constexpr unsigned MIN_FRAGMENTS = 2;

    explicit DspDevice(SoundCard *soundCard);

    void reset();
    void setFragment(unsigned bits, unsigned count);
    unsigned freeFragments();
    void submitFilled();

    SoundCard *card;
    SpinLock lock;
    bool busy;
    unsigned fragmentBits;
    unsigned fragments;
    size_t filled;
};

#endif
