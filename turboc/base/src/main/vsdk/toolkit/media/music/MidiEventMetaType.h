#ifndef __VSDK_MIDI_EVENT_META_TYPE__
#define __VSDK_MIDI_EVENT_META_TYPE__

#include "vsdk/toolkit/common/VSDK.h"

/**
What a meta event of a `MidiEvent` says. The event keeps the number of the ones
that are OTHER (`MidiEvent.getMetaNumber`).

C++ port of Java's `vsdk.toolkit.media.music.MidiEventMetaType`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`MidiEventMetaType::X` syntax; the constants go from 0 to COUNT - 1, and their
fields are in a table of the .cpp file.
*/
class MidiEventMetaType
{
  public:
    enum Value
    {
        /// The name of its track, as a text
        TRACK_NAME,
        /// The last event of each track
        END_OF_TRACK,
        /// The microseconds of a quarter note from its tick on
        TEMPO,
        /// Any other type: texts, time signatures, key signatures...
        OTHER,
        /// The event is not a meta one
        NONE
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 5 };

    MidiEventMetaType(Value v) : value(v)
    {
    }

    operator Value() const
    {
        return value;
    }

    /**
    The number in the file, or -1 for OTHER and NONE
    */
    int getNumber() const;

    /**
    The type of a number of a file, or OTHER
    */
    static MidiEventMetaType ofNumber(int number);

  private:
    Value value;
};

#endif
