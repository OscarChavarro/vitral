#ifndef __VSDK_PIANO_ROLL_VALUES__
#define __VSDK_PIANO_ROLL_VALUES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

/**
The values of something that the music changes while it plays, the volume or
the pan of a track, from 0 to 127: each one lasts up to the next change

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollValues`.
*/
class PianoRollValues
{
  private:
    int firstValue;
    ArrayList<double> times;
    ArrayList<int> values;

  public:
    /**
    @param inFirstValue the value before the first change
    */
    explicit PianoRollValues(int inFirstValue);

    /**
    Adds a change, after the ones added before
    */
    void addChange(double time, int value);

    long getChangeCount() const;

    int getValueAt(double time) const;
};

#endif
