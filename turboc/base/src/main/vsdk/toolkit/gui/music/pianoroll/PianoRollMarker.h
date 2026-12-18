#ifndef __VSDK_PIANO_ROLL_MARKER__
#define __VSDK_PIANO_ROLL_MARKER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
An event of a `PianoRollTrack` that is not a note: a change of program, of a
controller, of the pitch bend... at a second, with what it says

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollMarker`.
*/
class PianoRollMarker
{
  private:
    double time;
    String text;
    long event;

  public:
    // Only used by ArrayList
    PianoRollMarker();

    /**
    @param inEvent the index of the event in the music
    */
    PianoRollMarker(double inTime, const String &inText, long inEvent);

    double getTime() const;

    const String &getText() const;

    long getEvent() const;
};

inline double PianoRollMarker::getTime() const
{
    return time;
}

inline const String &PianoRollMarker::getText() const
{
    return text;
}

inline long PianoRollMarker::getEvent() const
{
    return event;
}

#endif
