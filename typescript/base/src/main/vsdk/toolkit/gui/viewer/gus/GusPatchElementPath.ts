import { SampledInstrumentPart } from "../../../media/music/synthesis/SampledInstrumentPart.js";
import { SampledInstrumentSection } from "../../../media/music/synthesis/SampledInstrumentSection.js";

/**
Port of `vsdk.toolkit.gui.viewer.gus.GusPatchElementPath`.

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
export class GusPatchElementPath {
    public static readonly INSTRUMENT = "gusPatch.patch";

    private static readonly REGIONS = GusPatchElementPath.INSTRUMENT + ".layers.layer[0].regions.";
    private static readonly REGION = /^region\[(\d+)\](?:\.(\w+))?.*$/;
    /// The fields of a region and their sections; the first field of a section is the one of its path
    private static readonly FIELDS = [
        "rootFrequency",
        "samples",
        "sampleRate",
        "loopStart",
        "loopEnd",
        "loopFractions",
        "envelope",
        "tremolo",
        "vibrato",
        "lowFrequency",
        "highFrequency",
        "scale",
        "scaleKey",
        "balance",
    ];
    private static readonly SECTIONS = [
        SampledInstrumentSection.ROOT,
        SampledInstrumentSection.SAMPLES,
        SampledInstrumentSection.RATE,
        SampledInstrumentSection.LOOP,
        SampledInstrumentSection.LOOP,
        SampledInstrumentSection.LOOP,
        SampledInstrumentSection.ENVELOPE,
        SampledInstrumentSection.TREMOLO,
        SampledInstrumentSection.VIBRATO,
        SampledInstrumentSection.KEYS,
        SampledInstrumentSection.KEYS,
        SampledInstrumentSection.SCALE,
        SampledInstrumentSection.SCALE,
        SampledInstrumentSection.BALANCE,
    ];

    private constructor() {}

    /**
    The part that a path names
    */
    public static partOf(elementName: string): SampledInstrumentPart {
        const region = GusPatchElementPath.REGION.exec(
            elementName.startsWith(GusPatchElementPath.REGIONS)
                ? elementName.substring(GusPatchElementPath.REGIONS.length)
                : "",
        );
        if (region === null) {
            return SampledInstrumentPart.ofInstrument();
        }
        const field = region[2] ?? "";
        let section = SampledInstrumentSection.REGION;
        for (let i = 0; i < GusPatchElementPath.FIELDS.length; i++) {
            if (GusPatchElementPath.FIELDS[i]! === field) {
                section = GusPatchElementPath.SECTIONS[i]!;
            }
        }
        return new SampledInstrumentPart(section, parseInt(region[1]!, 10));
    }

    /**
    The converse of `partOf`, for a viewer that asks its host to select what the user picked
    */
    public static pathOf(part: SampledInstrumentPart): string {
        if (part.getRegion() === SampledInstrumentPart.NONE) {
            return GusPatchElementPath.INSTRUMENT;
        }
        const path = GusPatchElementPath.REGIONS + "region[" + part.getRegion() + "]";
        for (let i = 0; i < GusPatchElementPath.FIELDS.length; i++) {
            if (GusPatchElementPath.SECTIONS[i]! === part.getSection()) {
                return path + "." + GusPatchElementPath.FIELDS[i]!;
            }
        }
        return path;
    }
}
