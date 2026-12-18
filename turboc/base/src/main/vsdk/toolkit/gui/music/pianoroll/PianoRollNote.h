#ifndef __VSDK_PIANO_ROLL_NOTE__
#define __VSDK_PIANO_ROLL_NOTE__

#include "vsdk/toolkit/common/VSDK.h"

/**
A note of a `PianoRollTrack`: a key of the piano pressed from a second to
another one

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollNote`.
*/
class PianoRollNote
{
  private:
    int key;
    int velocity;
    double start;
    double end;
    long event;

  public:
    // Only used by ArrayList
    PianoRollNote();

    /**
    @param inVelocity how hard the key is pressed, from 0 to 127
    @param inEvent the index, in the music, of the event that presses the key
    */
    PianoRollNote(int inKey, int inVelocity, double inStart, double inEnd, long inEvent);

    int getKey() const;

    int getVelocity() const;

    double getStart() const;

    double getEnd() const;

    long getEvent() const;
};

inline int PianoRollNote::getKey() const
{
    return key;
}

inline int PianoRollNote::getVelocity() const
{
    return velocity;
}

inline double PianoRollNote::getStart() const
{
    return start;
}

inline double PianoRollNote::getEnd() const
{
    return end;
}

inline long PianoRollNote::getEvent() const
{
    return event;
}

#endif
