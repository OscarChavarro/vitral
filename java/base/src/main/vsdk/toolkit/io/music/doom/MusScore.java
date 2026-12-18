package vsdk.toolkit.io.music.doom;

import java.util.ArrayList;

import vsdk.toolkit.media.music.MidiSequence;

/**
A music lump of the Doom engine (MUS) already converted to MIDI: its header,
its music as a `MidiSequence` of one track, and which event of that track is
each event of the lump, since the conversion adds some. Nothing above the
reader knows the events of MUS.
*/
public class MusScore
{
    private final MusHeader header;
    private final MidiSequence sequence;
    private final ArrayList<Integer> eventIndexes;

    public MusScore(MusHeader inHeader, MidiSequence inSequence, ArrayList<Integer> inEventIndexes)
    {
        header = inHeader;
        sequence = inSequence;
        eventIndexes = new ArrayList<Integer>(inEventIndexes);
    }

    public MusHeader getHeader()
    {
        return header;
    }

    public MidiSequence getSequence()
    {
        return sequence;
    }

    /**
    The events of the lump
    */
    public int getEventCount()
    {
        return eventIndexes.size();
    }

    /**
    The event of the track of the sequence made from an event of the lump
    */
    public int getMidiEventOf(int event)
    {
        return eventIndexes.get(event);
    }

    /**
    The event of the lump from which an event of the track was made, or -1
    for one that the conversion added
    */
    public int findEventOf(int midiEvent)
    {
        // The indexes grow
        int first = 0;
        int last = eventIndexes.size() - 1;
        while ( first <= last ) {
            final int middle = (first + last) / 2;
            final int found = eventIndexes.get(middle);
            if ( found == midiEvent ) {
                return middle;
            }
            if ( found < midiEvent ) {
                first = middle + 1;
            }
            else {
                last = middle - 1;
            }
        }
        return -1;
    }
}
