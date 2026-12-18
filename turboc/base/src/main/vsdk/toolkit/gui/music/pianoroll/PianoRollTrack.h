#ifndef __VSDK_PIANO_ROLL_TRACK__
#define __VSDK_PIANO_ROLL_TRACK__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollMarker.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollValues.h"

/**
A track of a `PianoRoll`: its notes and its other events, with the number and
the name that tell it apart, and the state that the user gives it: whether it
is shown, and its mixer. It knows nothing about the format of the music: a
track of it is a channel of MIDI (`MidiPianoRollTracks`), but it may be
anything with notes.

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollTrack`.
*/
class PianoRollTrack
{
  public:
    /// The volume and the pan of a track that follows the ones of the music
    enum { OF_THE_MUSIC = -1 };

  private:
    int number;
    String name;
    ArrayList<String> keyNames;
    ArrayList<PianoRollNote> notes;
    ArrayList<PianoRollMarker> markers;
    PianoRollValues volumes;
    PianoRollValues pans;
    ColorRgb color;
    BOOLEAN visible;
    BOOLEAN muted;
    BOOLEAN soloed;
    int volume;
    int pan;

  public:
    // Only used by ArrayList
    PianoRollTrack();

    /**
    @param inNumber the number that the user sees
    @param inKeyNames the name of each key, from 0, when they are not the
    notes of a piano (the instruments of a percussion); empty when they are
    @param inNotes in the order in which they start
    @param inMarkers in the order in which they happen
    */
    PianoRollTrack(int inNumber, const String &inName, const ArrayList<String> &inKeyNames,
                   const ArrayList<PianoRollNote> &inNotes, const ArrayList<PianoRollMarker> &inMarkers,
                   const PianoRollValues &inVolumes, const PianoRollValues &inPans);

    int getNumber() const;

    const String &getName() const;

    /**
    Whether its keys have names of their own, and are not the notes of a piano
    */
    BOOLEAN hasKeyNames() const;

    /**
    The name of a key, or an empty one when the track has none for it
    */
    String getKeyName(int key) const;

    long getNoteCount() const;

    const PianoRollNote &getNote(long index) const;

    long getMarkerCount() const;

    const PianoRollMarker &getMarker(long index) const;

    /**
    Whether the music has nothing in this track
    */
    BOOLEAN isEmpty() const;

    const ColorRgb &getColor() const;

    void setColor(const ColorRgb &inColor);

    /**
    Whether its notes are drawn; it is heard in any case
    */
    BOOLEAN isVisible() const;

    void setVisible(BOOLEAN inVisible);

    BOOLEAN isMuted() const;

    void setMuted(BOOLEAN inMuted);

    /**
    Whether it is one of the only tracks heard
    */
    BOOLEAN isSoloed() const;

    void setSoloed(BOOLEAN inSoloed);

    /**
    The volume that the user set, from 0 to 127, or OF_THE_MUSIC
    */
    int getVolume() const;

    void setVolume(int inVolume);

    /**
    The pan that the user set, from 0 (left) to 127 (right), or OF_THE_MUSIC
    */
    int getPan() const;

    void setPan(int inPan);

    /**
    The volume that is heard at a second
    */
    int getVolumeAt(double time) const;

    int getPanAt(double time) const;
};

inline int PianoRollTrack::getNumber() const
{
    return number;
}

inline const String &PianoRollTrack::getName() const
{
    return name;
}

inline const ColorRgb &PianoRollTrack::getColor() const
{
    return color;
}

inline BOOLEAN PianoRollTrack::isVisible() const
{
    return visible;
}

inline BOOLEAN PianoRollTrack::isMuted() const
{
    return muted;
}

inline BOOLEAN PianoRollTrack::isSoloed() const
{
    return soloed;
}

inline int PianoRollTrack::getVolume() const
{
    return volume;
}

inline int PianoRollTrack::getPan() const
{
    return pan;
}

#endif
