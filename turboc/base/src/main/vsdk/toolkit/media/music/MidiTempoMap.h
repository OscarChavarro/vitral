#ifndef __VSDK_MIDI_TEMPO_MAP__
#define __VSDK_MIDI_TEMPO_MAP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

class MidiSequence;

/**
The seconds of the ticks of a `MidiSequence`, and the ticks of its seconds:
its division and the changes of tempo of all of its tracks. Without any, a
quarter note lasts half a second. With the SMPTE division, a tick always
lasts the same.

C++ port of Java's `vsdk.toolkit.media.music.MidiTempoMap`.
*/
class MidiTempoMap
{
  public:
    /// The microseconds of a quarter note of a sequence that does not say it
    static const long DEFAULT_TEMPO;

  private:
    /// The tick where each tempo starts, its seconds, and the seconds of its ticks
    ArrayList<long> ticks;
    ArrayList<double> starts;
    ArrayList<double> tickLengths;

    void addTempo(long tick, double start, double tickLength);

  public:
    explicit MidiTempoMap(const MidiSequence &sequence);

    double getSeconds(double tick) const;

    double getTick(double seconds) const;
};

#endif
