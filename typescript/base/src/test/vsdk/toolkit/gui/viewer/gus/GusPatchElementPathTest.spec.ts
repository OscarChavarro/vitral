// Translation of java/base/src/test/vsdk/toolkit/gui/viewer/gus/GusPatchElementPathTest.java
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../../GTestAssertions.js";
import { GusPatchElementPath } from "vsdk/toolkit/gui/viewer/gus/GusPatchElementPath.js";
import { SampledInstrumentPart } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.js";
import { SampledInstrumentSection } from "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.js";

/**
The tests of GusPatchElementPath and of the numbers of SampledInstrumentPart.
*/
describe("GusPatchElementPathTest", () => {
    const REGION = "gusPatch.patch.layers.layer[0].regions.region[12]";

    const names = (path: string, section: SampledInstrumentSection, region: number): boolean => {
        return GusPatchElementPath.partOf(path).isSameAs(new SampledInstrumentPart(section, region));
    };

    it("FindsThePartOfAPath", () => {
        expectTrue(names(REGION, SampledInstrumentSection.REGION, 12));
        expectTrue(names(REGION + ".name", SampledInstrumentSection.REGION, 12));
        expectTrue(names(REGION + ".envelope.rates.rate[2]", SampledInstrumentSection.ENVELOPE, 12));
        expectTrue(names(REGION + ".loopEnd", SampledInstrumentSection.LOOP, 12));
        expectTrue(names(REGION + ".highFrequency", SampledInstrumentSection.KEYS, 12));
        expectTrue(names("gusPatch", SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE));
        expectTrue(
            names("gusPatch.patch.header.description", SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE),
        );
        expectTrue(names("wad.contents.GENMIDI", SampledInstrumentSection.INSTRUMENT, SampledInstrumentPart.NONE));
    });

    it("ThePathOfAPartIsOfThatPart", () => {
        for (let i = 1; i <= SampledInstrumentSection.BALANCE; i++) {
            const part = new SampledInstrumentPart(i, 3);
            expectTrue(GusPatchElementPath.partOf(GusPatchElementPath.pathOf(part)).isSameAs(part));
            expectTrue(SampledInstrumentPart.ofNumber(part.getNumber()).isSameAs(part));
        }
        expectEq("gusPatch.patch", GusPatchElementPath.pathOf(SampledInstrumentPart.ofInstrument()));
        expectEq(0, SampledInstrumentPart.ofInstrument().getNumber());
    });
});
