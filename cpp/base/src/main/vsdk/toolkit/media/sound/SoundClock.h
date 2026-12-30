#ifndef __VSDK_SOUND_CLOCK__
#define __VSDK_SOUND_CLOCK__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/SoundTimestamp.h"

/**
The clock of a sound card, from its timestamps: which frame goes with which
time of the computer. The crystal of a card is not the one of the computer, and
each timestamp has an error of its own, so a line is fitted to the last ones by
least squares. Its slope is the real sample rate.

With less than SHORTEST_SPAN of history, the slope is the nominal rate and only
the place of the line is fitted. A timestamp far from the line (a cut in the
sound) starts it again.

It is not synchronized.
*/
class SoundClock
{
  public:
    static constexpr int HISTORY = 2048;
    static constexpr long long SHORTEST_SPAN = 5000000000LL;
    static constexpr long long LARGEST_JUMP = 20000000LL;

  private:
    static constexpr double NANOSECONDS = 1.0e9;

    double nominalRate;
    java::ArrayList<SoundTimestamp> history;
    /// The place in `history` of the next timestamp, once it is full
    int nextIndex;
    /// The line: `originNanoTime + offset + (frame - originFrame) * nanosecondsPerFrame`
    SoundTimestamp origin;
    double offset;
    double nanosecondsPerFrame;
    long long restartCount;

    void fit();

  public:
    explicit SoundClock(double inNominalRate);
    void add(const SoundTimestamp &timestamp);
    bool isKnown() const;

    /**
    The time of a frame, which may be between two, in nanoseconds. 0 when no
    timestamp was added.
    */
    long long getNanoTimeOf(double frame) const;
    double getFrameAt(long long nanoTime) const;

    /**
    The frames in a second of the clock of the computer
    */
    double getSampleRate() const;

    /**
    How much faster than its nominal rate the card is, in parts per million; 0
    while the history is short
    */
    double getDrift() const;

    /**
    The times that the line started again after a jump
    */
    long long getRestartCount() const;
};

#endif
