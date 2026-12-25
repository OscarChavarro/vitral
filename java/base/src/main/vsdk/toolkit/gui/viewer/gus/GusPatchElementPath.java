package vsdk.toolkit.gui.viewer.gus;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

import vsdk.toolkit.media.music.synthesis.SampledInstrumentPart;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentSection;

/**
The element paths of a patch of the Gravis UltraSound that its viewer understands (see `GuiViewerController`), with the
names that `GusPatchPersistence` gives to what it reads:

| Path (prefix) | Part |
|---|---|
| `gusPatch.patch` | the instrument |
| `gusPatch.patch.layers.layer[0].regions.region[k]` | the region k |
| `...region[k].rootFrequency`, `samples`, `sampleRate`, `balance`, `envelope`, `tremolo`, `vibrato` | what it says |
| `...region[k].loopStart`, `loopEnd`, `loopFractions` | its loop |
| `...region[k].lowFrequency`, `highFrequency` | the keys that play it |
| `...region[k].scale`, `scaleKey` | its scale |

A path that goes deeper, or to another field, is the one of the nearest part. The regions of the layers after the first
one, which the patches do not use, are the instrument.
*/
public final class GusPatchElementPath
{
    public static final String INSTRUMENT = "gusPatch.patch";

    private static final String REGIONS = INSTRUMENT + ".layers.layer[0].regions.";
    /// BORROW: constant.
    private static final Pattern REGION = Pattern.compile("^region\\[(\\d+)\\](?:\\.(\\w+))?.*$");
    /// The fields of a region and their sections; the first field of a section is the one of its path
    /// BORROW: constant.
    private static final String[] FIELDS = {
        "rootFrequency", "samples", "sampleRate", "loopStart", "loopEnd", "loopFractions", "envelope", "tremolo",
        "vibrato", "lowFrequency", "highFrequency", "scale", "scaleKey", "balance"
    };
    private static final SampledInstrumentSection[] SECTIONS = {
        SampledInstrumentSection.ROOT, SampledInstrumentSection.SAMPLES, SampledInstrumentSection.RATE,
        SampledInstrumentSection.LOOP, SampledInstrumentSection.LOOP, SampledInstrumentSection.LOOP,
        SampledInstrumentSection.ENVELOPE, SampledInstrumentSection.TREMOLO, SampledInstrumentSection.VIBRATO,
        SampledInstrumentSection.KEYS, SampledInstrumentSection.KEYS, SampledInstrumentSection.SCALE,
        SampledInstrumentSection.SCALE, SampledInstrumentSection.BALANCE
    };

    private GusPatchElementPath()
    {
    }

    /**
    The part that a path names
    */
    public static SampledInstrumentPart partOf(String elementName)
    {
        final Matcher region = REGION.matcher(elementName.startsWith(REGIONS) ?
            elementName.substring(REGIONS.length()) : "");
        if ( !region.matches() ) {
            return SampledInstrumentPart.ofInstrument();
        }
        final String field = region.group(2) == null ? "" : region.group(2);
        SampledInstrumentSection section = SampledInstrumentSection.REGION;
        for ( int i = 0; i < FIELDS.length; i++ ) {
            if ( FIELDS[i].equals(field) ) {
                section = SECTIONS[i];
            }
        }
        return new SampledInstrumentPart(section, Integer.parseInt(region.group(1)));
    }

    /**
    The converse of `partOf`, for a viewer that asks its host to select what the user picked
    */
    public static String pathOf(SampledInstrumentPart part)
    {
        if ( part.getRegion() == SampledInstrumentPart.NONE ) {
            return INSTRUMENT;
        }
        final String path = REGIONS + "region[" + part.getRegion() + "]";
        for ( int i = 0; i < FIELDS.length; i++ ) {
            if ( SECTIONS[i] == part.getSection() ) {
                return path + "." + FIELDS[i];
            }
        }
        return path;
    }
}
