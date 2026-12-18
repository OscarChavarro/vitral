#ifndef __VSDK_MIDI_EVENT_CONTROLLER__
#define __VSDK_MIDI_EVENT_CONTROLLER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
What a CONTROL_CHANGE of a `MidiEvent` changes in its channel, with the number
that General MIDI gives it. The event keeps the number of the ones that are
OTHER (its first data number).

C++ port of Java's `vsdk.toolkit.media.music.MidiEventController`.
C++ port note: a C++98 replacement of Java's enumeration, which keeps the
`MidiEventController::X` syntax; the constants go from 0 to COUNT - 1, and their
fields are in a table of the .cpp file.
*/
class MidiEventController
{
  public:
    enum Value
    {
        BANK,
        MODULATION,
        VOLUME,
        /// From 0 (left) to 127 (right)
        PAN,
        /// A part of the volume, for the changes inside a music
        EXPRESSION,
        BANK_LOW_BITS,
        SUSTAIN_PEDAL,
        SOFT_PEDAL,
        REVERB,
        CHORUS,
        ALL_SOUNDS_OFF,
        RESET_ALL,
        ALL_NOTES_OFF,
        MONO,
        POLY,
        /// Any other controller
        OTHER,
        /// The event does not change a controller
        NONE
    };

    /// The number of constants, as the length of Java's `values()`
    enum { COUNT = 17 };

    MidiEventController(Value v) : value(v)
    {
    }

    operator Value() const
    {
        return value;
    }

    /**
    The first data number of its events, or -1 for OTHER and NONE
    */
    int getNumber() const;

    /**
    Its name in words
    */
    String getLabel() const;

    /**
    The controller of the first data number of an event, or OTHER
    */
    static MidiEventController ofNumber(int number);

  private:
    Value value;
};

#endif
