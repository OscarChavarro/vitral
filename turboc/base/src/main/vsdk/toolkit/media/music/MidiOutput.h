#ifndef __VSDK_MIDI_OUTPUT__
#define __VSDK_MIDI_OUTPUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class MidiEngine;
class MidiSequence;

/**
One of the ways of hearing a music, with a name for the user

C++ port of Java's `vsdk.toolkit.media.music.MidiOutput`.
*/
class MidiOutput
{
  public:
    virtual ~MidiOutput()
    {
    }

    virtual String getName() const = 0;

    /**
    What plays a sequence in this output, silent yet; it is owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    virtual MidiEngine *createEngine(const MidiSequence &sequence) = 0;
};

#endif
