package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
A track of a `MidiSequence`: its events, in the order in which they happen
*/
public class MidiTrack
{
    private final ArrayList<MidiEvent> events;

    public MidiTrack()
    {
        events = new ArrayList<MidiEvent>();
    }

    public void addEvent(MidiEvent event)
    {
        events.add(event);
    }

    public int getEventCount()
    {
        return events.size();
    }

    public MidiEvent getEvent(int index)
    {
        return events.get(index);
    }

    /**
    The tick of the last event, where the track ends; 0 for an empty one
    */
    public int getLastTick()
    {
        return events.isEmpty() ? 0 : events.get(events.size() - 1).getTick();
    }

    /**
    The name that a meta event gives to the track, or an empty one
    */
    public String getName()
    {
        for ( int i = 0; i < events.size(); i++ ) {
            if ( events.get(i).getMetaType() == MidiEventMetaType.TRACK_NAME ) {
                return events.get(i).getText();
            }
        }
        return "";
    }
}
