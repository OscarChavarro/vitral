package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
A note of a `MidiTrack`: a key of a channel from the event that presses it to
the one that releases it, presses it again or silences its channel, or to the
end of the track
*/
public final class MidiNote
{
    private final int channel;
    private final int key;
    private final int velocity;
    private final int startTick;
    private final int endTick;
    private final int eventIndex;

    public MidiNote(int inChannel, int inKey, int inVelocity, int inStartTick, int inEndTick, int inEventIndex)
    {
        channel = inChannel;
        key = inKey;
        velocity = inVelocity;
        startTick = inStartTick;
        endTick = inEndTick;
        eventIndex = inEventIndex;
    }

    /**
    The notes of a track, in the order in which they start
    */
    public static ArrayList<MidiNote> notesOf(MidiTrack track)
    {
        // The tick where the note of each event ends, for the events that press a key
        final int[] endTicks = new int[track.getEventCount()];
        // The event that pressed each key of each channel and was not released yet
        final int[] pressedBy = new int[GeneralMidi.CHANNELS * GeneralMidi.KEYS];
        for ( int at = 0; at < pressedBy.length; at++ ) {
            pressedBy[at] = -1;
        }
        for ( int i = 0; i < track.getEventCount(); i++ ) {
            final MidiEvent event = track.getEvent(i);
            final int firstKey = event.getChannel() * GeneralMidi.KEYS;
            endTicks[i] = track.getLastTick();
            if ( event.isKeyPress() || event.isKeyRelease() ) {
                release(pressedBy, firstKey + event.getData(0), endTicks, event.getTick());
                pressedBy[firstKey + event.getData(0)] = event.isKeyPress() ? i : -1;
            }
            else if ( silencesItsChannel(event) ) {
                for ( int key = 0; key < GeneralMidi.KEYS; key++ ) {
                    release(pressedBy, firstKey + key, endTicks, event.getTick());
                }
            }
        }
        ArrayList<MidiNote> notes = new ArrayList<MidiNote>();
        for ( int i = 0; i < track.getEventCount(); i++ ) {
            final MidiEvent event = track.getEvent(i);
            if ( event.isKeyPress() ) {
                notes.add(new MidiNote(event.getChannel(), event.getData(0), event.getData(1), event.getTick(),
                    endTicks[i], i));
            }
        }
        return notes;
    }

    /// BORROW: `pressedByRef`: valid during the call.
    private static void release(int[] pressedByRef, int at, int[] endTicks, int tick)
    {
        if ( pressedByRef[at] >= 0 ) {
            endTicks[pressedByRef[at]] = tick;
            pressedByRef[at] = -1;
        }
    }

    private static boolean silencesItsChannel(MidiEvent event)
    {
        return event.getController() == MidiEventController.ALL_NOTES_OFF ||
            event.getController() == MidiEventController.ALL_SOUNDS_OFF;
    }

    public int getChannel()
    {
        return channel;
    }

    public int getKey()
    {
        return key;
    }

    public int getVelocity()
    {
        return velocity;
    }

    public int getStartTick()
    {
        return startTick;
    }

    public int getEndTick()
    {
        return endTick;
    }

    /**
    The index in its track of the event that presses the key
    */
    public int getEventIndex()
    {
        return eventIndex;
    }
}
