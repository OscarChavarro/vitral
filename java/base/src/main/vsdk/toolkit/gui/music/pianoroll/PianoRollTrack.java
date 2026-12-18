package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;

/**
A track of a `PianoRoll`: its notes and its other events, with the number and
the name that tell it apart, and the state that the user gives it: whether it
is shown, and its mixer. It knows nothing about the format of the music: a
track of it is a channel of MIDI (`MidiPianoRollTracks`), but it may be
anything with notes.
*/
public class PianoRollTrack
{
    /// The volume and the pan of a track that follows the ones of the music
    public static final int OF_THE_MUSIC = -1;

    private final int number;
    private final String name;
    private final ArrayList<String> keyNames;
    private final ArrayList<PianoRollNote> notes;
    private final ArrayList<PianoRollMarker> markers;
    private final PianoRollValues volumes;
    private final PianoRollValues pans;
    private ColorRgb color;
    private boolean visible;
    private boolean muted;
    private boolean soloed;
    private int volume;
    private int pan;

    /**
    @param inNumber the number that the user sees
    @param inKeyNames the name of each key, from 0, when they are not the
    notes of a piano (the instruments of a percussion); empty when they are
    @param inNotes in the order in which they start
    @param inMarkers in the order in which they happen
    */
    public PianoRollTrack(int inNumber, String inName, ArrayList<String> inKeyNames, ArrayList<PianoRollNote> inNotes,
                          ArrayList<PianoRollMarker> inMarkers, PianoRollValues inVolumes, PianoRollValues inPans)
    {
        number = inNumber;
        name = inName;
        keyNames = inKeyNames;
        notes = inNotes;
        markers = inMarkers;
        volumes = inVolumes;
        pans = inPans;
        color = new ColorRgb(1.0, 1.0, 1.0);
        visible = true;
        muted = false;
        soloed = false;
        volume = OF_THE_MUSIC;
        pan = OF_THE_MUSIC;
    }

    public int getNumber()
    {
        return number;
    }

    public String getName()
    {
        return name;
    }

    /**
    Whether its keys have names of their own, and are not the notes of a piano
    */
    public boolean hasKeyNames()
    {
        return keyNames.size() > 0;
    }

    /**
    The name of a key, or an empty one when the track has none for it
    */
    public String getKeyName(int key)
    {
        return key >= 0 && key < keyNames.size() ? keyNames.get(key) : "";
    }

    public int getNoteCount()
    {
        return notes.size();
    }

    public PianoRollNote getNote(int index)
    {
        return notes.get(index);
    }

    public int getMarkerCount()
    {
        return markers.size();
    }

    public PianoRollMarker getMarker(int index)
    {
        return markers.get(index);
    }

    /**
    Whether the music has nothing in this track
    */
    public boolean isEmpty()
    {
        return notes.isEmpty() && markers.isEmpty();
    }

    public ColorRgb getColor()
    {
        return color;
    }

    public void setColor(ColorRgb inColor)
    {
        color = inColor;
    }

    /**
    Whether its notes are drawn; it is heard in any case
    */
    public boolean isVisible()
    {
        return visible;
    }

    public void setVisible(boolean inVisible)
    {
        visible = inVisible;
    }

    public boolean isMuted()
    {
        return muted;
    }

    public void setMuted(boolean inMuted)
    {
        muted = inMuted;
    }

    /**
    Whether it is one of the only tracks heard
    */
    public boolean isSoloed()
    {
        return soloed;
    }

    public void setSoloed(boolean inSoloed)
    {
        soloed = inSoloed;
    }

    /**
    The volume that the user set, from 0 to 127, or OF_THE_MUSIC
    */
    public int getVolume()
    {
        return volume;
    }

    public void setVolume(int inVolume)
    {
        volume = inVolume;
    }

    /**
    The pan that the user set, from 0 (left) to 127 (right), or OF_THE_MUSIC
    */
    public int getPan()
    {
        return pan;
    }

    public void setPan(int inPan)
    {
        pan = inPan;
    }

    /**
    The volume that is heard at a second
    */
    public int getVolumeAt(double time)
    {
        return volume == OF_THE_MUSIC ? volumes.getValueAt(time) : volume;
    }

    public int getPanAt(double time)
    {
        return pan == OF_THE_MUSIC ? pans.getValueAt(time) : pan;
    }
}
