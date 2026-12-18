package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
The seconds of the ticks of a `MidiSequence`, and the ticks of its seconds:
its division and the changes of tempo of all of its tracks. Without any, a
quarter note lasts half a second. With the SMPTE division, a tick always
lasts the same.
*/
public class MidiTempoMap
{
    /// The microseconds of a quarter note of a sequence that does not say it
    public static final int DEFAULT_TEMPO = 500000;

    private static final double MICROSECONDS = 1000000.0;

    /// The tick where each tempo starts, its seconds, and the seconds of its ticks
    private final ArrayList<Integer> ticks;
    private final ArrayList<Double> starts;
    private final ArrayList<Double> tickLengths;

    public MidiTempoMap(MidiSequence sequence)
    {
        ticks = new ArrayList<Integer>();
        starts = new ArrayList<Double>();
        tickLengths = new ArrayList<Double>();
        final int division = sequence.getDivision();
        if ( (division & 0x8000) != 0 ) {
            // The high byte is minus the frames of a second, and the low one the ticks of a frame
            final int framesPerSecond = 256 - (division >> 8);
            addTempo(0, 0.0, 1.0 / Math.max(1, framesPerSecond * (division & 0xFF)));
            return;
        }
        final double ticksPerQuarter = Math.max(1, division);
        addTempo(0, 0.0, DEFAULT_TEMPO / MICROSECONDS / ticksPerQuarter);
        final ArrayList<MidiEvent> events = sequence.getEventsInOrder();
        for ( int i = 0; i < events.size(); i++ ) {
            final MidiEvent event = events.get(i);
            if ( event.getMetaType() == MidiEventMetaType.TEMPO ) {
                addTempo(event.getTick(), getSeconds(event.getTick()),
                    event.getTempo() / MICROSECONDS / ticksPerQuarter);
            }
        }
    }

    private void addTempo(int tick, double start, double tickLength)
    {
        ticks.add(tick);
        starts.add(start);
        tickLengths.add(tickLength);
    }

    public double getSeconds(double tick)
    {
        int tempo = ticks.size() - 1;
        while ( tempo > 0 && ticks.get(tempo) > tick ) {
            tempo--;
        }
        return starts.get(tempo) + (tick - ticks.get(tempo)) * tickLengths.get(tempo);
    }

    public double getTick(double seconds)
    {
        int tempo = starts.size() - 1;
        while ( tempo > 0 && starts.get(tempo) > seconds ) {
            tempo--;
        }
        return ticks.get(tempo) + (seconds - starts.get(tempo)) / tickLengths.get(tempo);
    }
}
