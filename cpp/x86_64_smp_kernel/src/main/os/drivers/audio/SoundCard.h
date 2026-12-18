#ifndef __SOUND_CARD__
#define __SOUND_CARD__
#include <stddef.h>
#include <stdint.h>

// The playback side of a sound card: a ring of fragments of 16-bit little-endian stereo samples in memory that the card
// reads by itself. It stops alone, in silence, after the last fragment given, and goes on when it gets another one.
// DspDevice, which serializes the calls, gives it to the programs as /dev/dsp.
class SoundCard {
public:
    static constexpr unsigned CHANNELS = 2;
    static constexpr size_t FRAME_BYTES = 2 * CHANNELS;

    virtual ~SoundCard() {}

    // The most fragments that can wait to be played, and the most bytes of each one.
    virtual unsigned fragmentCount() const = 0;
    virtual size_t fragmentSize() const = 0;
    // The sample rate the card has afterwards, the nearest one to the rate asked for.
    virtual unsigned setRate(unsigned hertz) = 0;
    // Stops at once and forgets the fragments given.
    virtual void stop() = 0;
    // The memory of the fragment to fill next, which the card does not read until it is submitted.
    virtual uint8_t *nextFragment() = 0;
    virtual void submit(size_t bytes) = 0;
    // What is not heard yet, with the fragment being played.
    virtual unsigned pendingFragments() = 0;
    virtual size_t pendingBytes() = 0;

protected:
    SoundCard() {}

private:
    SoundCard(const SoundCard &) = delete;
    SoundCard &operator=(const SoundCard &) = delete;
};

#endif
