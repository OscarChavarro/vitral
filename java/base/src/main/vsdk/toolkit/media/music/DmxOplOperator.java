package vsdk.toolkit.media.music;

/**
An operator of a voice of the OPL chip (a Yamaha YM3812) in an instrument of DMX: the values that DMX writes to its
registers, as the GENMIDI lump keeps them
*/
public class DmxOplOperator
{
    private final int tremolo;
    private final int attack;
    private final int sustain;
    private final int waveform;
    private final int scale;
    private final int level;

    /**
    A silent operator, for the lists
    */
    public DmxOplOperator()
    {
        this(0, 0, 0, 0, 0, 0);
    }

    public DmxOplOperator(int inTremolo, int inAttack, int inSustain, int inWaveform, int inScale, int inLevel)
    {
        tremolo = inTremolo;
        attack = inAttack;
        sustain = inSustain;
        waveform = inWaveform;
        scale = inScale;
        level = inLevel;
    }

    /**
    The register 0x20: tremolo, vibrato, sustain, key scaling and multiplier
    */
    public int getTremolo()
    {
        return tremolo;
    }

    /**
    The register 0x60: attack and decay
    */
    public int getAttack()
    {
        return attack;
    }

    /**
    The register 0x80: sustain and release
    */
    public int getSustain()
    {
        return sustain;
    }

    /**
    The register 0xE0: the waveform
    */
    public int getWaveform()
    {
        return waveform;
    }

    /**
    The key scaling of the level, the high bits of the register 0x40
    */
    public int getScale()
    {
        return scale;
    }

    /**
    The output level, the low bits of the register 0x40
    */
    public int getLevel()
    {
        return level;
    }
}
