package vsdk.toolkit.gui.viewer.gus;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.music.synthesis.SampledInstrumentPart;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentSection;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of GusPatchElementPath and of the numbers of SampledInstrumentPart.
*/
class GusPatchElementPathTest
{
    private static final String REGION = "gusPatch.patch.layers.layer[0].regions.region[12]";

    private static boolean names(String path, SampledInstrumentSection section, int region)
    {
        return GusPatchElementPath.partOf(path).isSameAs(new SampledInstrumentPart(section, region));
    }

    @Test
    void findsThePartOfAPath()
    {
        expectTrue(names(REGION, SampledInstrumentSection.REGION, 12));
        expectTrue(names(REGION + ".name", SampledInstrumentSection.REGION, 12));
        expectTrue(names(REGION + ".envelope.rates.rate[2]", SampledInstrumentSection.ENVELOPE, 12));
        expectTrue(names(REGION + ".loopEnd", SampledInstrumentSection.LOOP, 12));
        expectTrue(names(REGION + ".highFrequency", SampledInstrumentSection.KEYS, 12));
        expectTrue(names("gusPatch", SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE));
        expectTrue(names("gusPatch.patch.header.description", SampledInstrumentSection.INSTRUMENT,
            SampledInstrumentPart.NONE));
        expectTrue(names("wad.contents.GENMIDI", SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE));
    }

    @Test
    void thePathOfAPartIsOfThatPart()
    {
        final SampledInstrumentSection[] sections = SampledInstrumentSection.values();
        for ( int i = 1; i < sections.length; i++ ) {
            final SampledInstrumentPart part = new SampledInstrumentPart(sections[i], 3);
            expectTrue(GusPatchElementPath.partOf(GusPatchElementPath.pathOf(part)).isSameAs(part));
            expectTrue(SampledInstrumentPart.ofNumber(part.getNumber()).isSameAs(part));
        }
        expectEq("gusPatch.patch", GusPatchElementPath.pathOf(SampledInstrumentPart.ofInstrument()));
        expectEq(0, SampledInstrumentPart.ofInstrument().getNumber());
    }
}
