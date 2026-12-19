package vsdk.toolkit.media.music.synthesis;

/**
A part of a `SampledInstrument` that the user points to: the instrument, one of its regions or something of a region
*/
public final class SampledInstrumentPart
{
    public static final int NONE = -1;

    private static final int SECTIONS = SampledInstrumentSection.values().length;

    private final SampledInstrumentSection section;
    private final int region;

    /**
    @param inRegion the index of the region, or NONE for the whole instrument
    */
    public SampledInstrumentPart(SampledInstrumentSection inSection, int inRegion)
    {
        section = inSection;
        region = inRegion;
    }

    public static SampledInstrumentPart ofInstrument()
    {
        return new SampledInstrumentPart(SampledInstrumentSection.INSTRUMENT, NONE);
    }

    /**
    The part of a number of `getNumber`
    */
    public static SampledInstrumentPart ofNumber(int number)
    {
        return new SampledInstrumentPart(SampledInstrumentSection.values()[number % SECTIONS], number / SECTIONS - 1);
    }

    /**
    A number for each part, which is 0 for the whole instrument
    */
    public int getNumber()
    {
        return (region + 1) * SECTIONS + section.ordinal();
    }

    public SampledInstrumentSection getSection()
    {
        return section;
    }

    public int getRegion()
    {
        return region;
    }

    public boolean isSameAs(SampledInstrumentPart other)
    {
        return section == other.section && region == other.region;
    }
}
