#ifndef __VSDK_MIDI_PLAYER_STATE__
#define __VSDK_MIDI_PLAYER_STATE__

#include "vsdk/toolkit/common/VSDK.h"

/**
What a `MidiPlayer` does

C++ port of Java's `vsdk.toolkit.media.music.MidiPlayerState`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`MidiPlayerState::X` syntax.
*/
class MidiPlayerState
{
  public:
    enum Value
    {
        STOPPED,
        PLAYING,
        PAUSED
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 3 };

    MidiPlayerState(Value v) : value(v)
    {
    }

    operator Value() const
    {
        return value;
    }

  private:
    Value value;
};

#endif
