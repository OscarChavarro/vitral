package vsdk.toolkit.media.sound;

import java.util.ArrayList;

/**
A sound of the PC speaker, as the DMX sound library of the Doom engine plays it (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): one tone for each 1/140 of a second, 0 for the silence and from 1 to 127
an index in the table of frequencies of DMX. The tones are unsigned bytes, from 0 to 255.
*/
public class PcSpeakerSound
{
    /// The tones of a second
    public static final int TONES_PER_SECOND = 140;

    private final ArrayList<Integer> tones;

    public PcSpeakerSound(ArrayList<Integer> inTones)
    {
        tones = new ArrayList<Integer>(inTones);
    }

    /**
    The number of tones
    */
    public int getLength()
    {
        return tones.size();
    }

    public int getTone(int index)
    {
        return tones.get(index);
    }

    public ArrayList<Integer> getTones()
    {
        return tones;
    }
}
