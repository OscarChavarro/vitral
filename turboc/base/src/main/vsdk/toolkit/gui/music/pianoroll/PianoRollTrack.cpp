#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"

PianoRollTrack::PianoRollTrack()
    : number(0), name(), keyNames(), notes(), markers(), volumes(0), pans(0), color(1.0, 1.0, 1.0), visible(TRUE),
      muted(FALSE), soloed(FALSE), volume(OF_THE_MUSIC), pan(OF_THE_MUSIC)
{
}

PianoRollTrack::PianoRollTrack(int inNumber, const String &inName, const ArrayList<String> &inKeyNames,
                               const ArrayList<PianoRollNote> &inNotes, const ArrayList<PianoRollMarker> &inMarkers,
                               const PianoRollValues &inVolumes, const PianoRollValues &inPans)
    : number(inNumber), name(inName), keyNames(inKeyNames), notes(inNotes), markers(inMarkers), volumes(inVolumes),
      pans(inPans), color(1.0, 1.0, 1.0), visible(TRUE), muted(FALSE), soloed(FALSE), volume(OF_THE_MUSIC),
      pan(OF_THE_MUSIC)
{
}

BOOLEAN PianoRollTrack::hasKeyNames() const
{
    return keyNames.size() > 0;
}

String PianoRollTrack::getKeyName(int key) const
{
    if (key < 0 || key >= keyNames.size())
    {
        return String();
    }
    return keyNames.get(key);
}

long PianoRollTrack::getNoteCount() const
{
    return notes.size();
}

const PianoRollNote &PianoRollTrack::getNote(long index) const
{
    return notes.get(index);
}

long PianoRollTrack::getMarkerCount() const
{
    return markers.size();
}

const PianoRollMarker &PianoRollTrack::getMarker(long index) const
{
    return markers.get(index);
}

BOOLEAN PianoRollTrack::isEmpty() const
{
    return notes.isEmpty() && markers.isEmpty();
}

void PianoRollTrack::setColor(const ColorRgb &inColor)
{
    color = inColor;
}

void PianoRollTrack::setVisible(BOOLEAN inVisible)
{
    visible = inVisible;
}

void PianoRollTrack::setMuted(BOOLEAN inMuted)
{
    muted = inMuted;
}

void PianoRollTrack::setSoloed(BOOLEAN inSoloed)
{
    soloed = inSoloed;
}

void PianoRollTrack::setVolume(int inVolume)
{
    volume = inVolume;
}

void PianoRollTrack::setPan(int inPan)
{
    pan = inPan;
}

int PianoRollTrack::getVolumeAt(double time) const
{
    return volume == OF_THE_MUSIC ? volumes.getValueAt(time) : volume;
}

int PianoRollTrack::getPanAt(double time) const
{
    return pan == OF_THE_MUSIC ? pans.getValueAt(time) : pan;
}
