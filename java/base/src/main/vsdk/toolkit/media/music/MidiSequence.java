package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
The music of a Standard MIDI File, whatever the format it was read from: its
format (0: one track; 1: tracks played together; 2: sequences played one by
one), its division (the ticks of a quarter note, or SMPTE frames and ticks
when its high bit is set), and its tracks of events.

`MidiTempoMap` gives the seconds of its ticks, `MidiNote` its notes, and
`MidiPlayer` plays it.
*/
public class MidiSequence
{
    public static final int ONE_TRACK = 0;
    public static final int SIMULTANEOUS_TRACKS = 1;
    public static final int SEQUENTIAL_TRACKS = 2;

    private final int format;
    private final int division;
    private final ArrayList<MidiTrack> tracks;

    public MidiSequence(int inFormat, int inDivision, ArrayList<MidiTrack> inTracks)
    {
        format = inFormat;
        division = inDivision;
        tracks = new ArrayList<MidiTrack>(inTracks);
    }

    public int getFormat()
    {
        return format;
    }

    public int getDivision()
    {
        return division;
    }

    public int getTrackCount()
    {
        return tracks.size();
    }

    public MidiTrack getTrack(int track)
    {
        return tracks.get(track);
    }

    /**
    The tick where the last track ends
    */
    public int getLastTick()
    {
        int last = 0;
        for ( int i = 0; i < tracks.size(); i++ ) {
            last = Math.max(last, tracks.get(i).getLastTick());
        }
        return last;
    }

    /**
    Every event of the tracks in the order in which they are played: by their
    ticks, and at the same tick the ones of the first tracks before
    */
    public ArrayList<MidiEvent> getEventsInOrder()
    {
        final int[] next = new int[tracks.size()];
        ArrayList<MidiEvent> ordered = new ArrayList<MidiEvent>();
        for ( ;; ) {
            int first = -1;
            for ( int i = 0; i < tracks.size(); i++ ) {
                if ( next[i] < tracks.get(i).getEventCount() &&
                     (first < 0 || eventAt(i, next).getTick() < eventAt(first, next).getTick()) ) {
                    first = i;
                }
            }
            if ( first < 0 ) {
                return ordered;
            }
            ordered.add(eventAt(first, next));
            next[first]++;
        }
    }

    private MidiEvent eventAt(int track, int[] next)
    {
        return tracks.get(track).getEvent(next[track]);
    }
}
