package vsdk.toolkit.media.doom;

import vsdk.toolkit.media.sound.PcmSound;

/**
A sound of a WAD file of the Doom engine seen as its lump, ready to be played
or saved: the name of the lump, its samples and its format in words. A
digitized sound (DS*) has its own samples, and a sound of the PC speaker (DP*)
the square waves of its tones.
*/
public class DoomSoundLump
{
    private final String name;
    private final PcmSound sound;
    private final String description;

    public DoomSoundLump(String inName, PcmSound inSound, String inDescription)
    {
        name = inName;
        sound = inSound;
        description = inDescription;
    }

    public String getName()
    {
        return name;
    }

    public PcmSound getSound()
    {
        return sound;
    }

    /**
    The format of the lump: `11025 Hz, 8 bits, mono`, or `PC speaker, 27 tones`
    */
    public String getDescription()
    {
        return description;
    }

    /**
    The name and the format, as a player shows them
    */
    public String describe()
    {
        return name + "  " + description;
    }
}
