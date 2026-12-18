package vsdk.toolkit.gui.music.pianoroll;

import java.util.ArrayList;

/**
The values of something that the music changes while it plays, the volume or
the pan of a track, from 0 to 127: each one lasts up to the next change
*/
public class PianoRollValues
{
    private final int firstValue;
    private final ArrayList<Double> times;
    private final ArrayList<Integer> values;

    /**
    @param inFirstValue the value before the first change
    */
    public PianoRollValues(int inFirstValue)
    {
        firstValue = inFirstValue;
        times = new ArrayList<Double>();
        values = new ArrayList<Integer>();
    }

    /**
    Adds a change, after the ones added before
    */
    public void addChange(double time, int value)
    {
        times.add(time);
        values.add(value);
    }

    public int getChangeCount()
    {
        return times.size();
    }

    public int getValueAt(double time)
    {
        int value = firstValue;
        for ( int i = 0; i < times.size() && times.get(i) <= time; i++ ) {
            value = values.get(i);
        }
        return value;
    }
}
