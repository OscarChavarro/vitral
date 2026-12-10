package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
The music of a Standard MIDI File: its format (0: one track; 1: tracks
played together; 2: sequences played one by one), its division (the ticks
of a quarter note, or SMPTE frames and ticks when its high bit is set), and
its tracks: the data of each MTrk chunk, delta times and events, without
the header of the chunk. The bytes are unsigned, from 0 to 255.
*/
public class MidiSequence
{
    public static final int ONE_TRACK = 0;
    public static final int SIMULTANEOUS_TRACKS = 1;
    public static final int SEQUENTIAL_TRACKS = 2;

    private final int format;
    private final int division;
    private final ArrayList<ArrayList<Integer>> tracks;

    public MidiSequence(int inFormat, int inDivision, ArrayList<ArrayList<Integer>> inTracks)
    {
        format = inFormat;
        division = inDivision;
        tracks = new ArrayList<ArrayList<Integer>>();
        for ( int i = 0; i < inTracks.size(); i++ ) {
            tracks.add(new ArrayList<Integer>(inTracks.get(i)));
        }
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

    public ArrayList<Integer> getTrack(int track)
    {
        return tracks.get(track);
    }
}
