// Port of cpp/base/src/test/vsdk/toolkit/common/color/toneMapping/ToneMapTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNear } from "../../../GTestAssertions.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { ToneMap } from "vsdk/toolkit/common/color/toneMapping/ToneMap.js";
import { ToneMappingContext } from "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.js";
import { WardToneMap } from "vsdk/toolkit/common/color/toneMapping/WardToneMap.js";
import { RevisedTumblinRushmeierToneMap } from "vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.js";
import { FerwerdaToneMap } from "vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.js";

function displayValueOf(toneMap: ToneMap, worldAdaptationLuminance: number, radiance: ColorRgb): ColorRgb {
    const context = new ToneMappingContext(1.0e-6);
    context.setRealWorldAdaptionLuminance(worldAdaptationLuminance);
    toneMap.init(context);
    return toneMap.scaleForDisplay(radiance);
}

describe("ToneMapTest", () => {
    it("WardMatchesTheGemScalefactor", () => {
        // 1. Arrange
        // [WARD1994] p. 418: sf = (1 / L_dmax) [(1.219 + (L_dmax / 2)^0.4) / (1.219 + L_wa^0.4)]^2.5
        const context = new ToneMappingContext(1.0e-6);
        const ward = new WardToneMap();
        ward.init(context);
        const ldMax = context.getMaximumDisplayLuminance();
        const lwa = context.getRealWorldAdaptionLuminance();
        const sf =
            JavaMath.pow((1.219 + JavaMath.pow(ldMax / 2.0, 0.4)) / (1.219 + JavaMath.pow(lwa, 0.4)), 2.5) / ldMax;
        const expected = 0.01 * context.getColorSpace().getEfficacyInLumensPerWatt() * sf;

        // Action
        const display = ward.scaleForDisplay(new ColorRgb(0.01, 0.01, 0.01));

        // Assert
        expectNear(display.getR(), expected, 1.0e-12);
        expectNear(display.getG(), expected, 1.0e-12);
        expectNear(display.getB(), expected, 1.0e-12);
    });

    it("RevisedTumblinRushmeierDependsOnWorldAdaptation", () => {
        // 1. Arrange
        const toneMap = new RevisedTumblinRushmeierToneMap();
        const radiance = new ColorRgb(0.05, 0.05, 0.05);

        // Action
        const dim = displayValueOf(toneMap, 1.0, radiance);
        const bright = displayValueOf(toneMap, 1000.0, radiance);

        // Assert
        expectGt(dim.getG(), 0.0);
        expectGt(dim.getG(), bright.getG());
    });

    it("FerwerdaIsNotBlack", () => {
        // 1. Arrange
        const toneMap = new FerwerdaToneMap();

        // Action
        const display = displayValueOf(toneMap, 10.0, new ColorRgb(0.01, 0.02, 0.03));

        // Assert
        expectGt(display.getR(), 0.0);
        expectGt(display.getG(), 0.0);
        expectGt(display.getB(), 0.0);
    });

    it("FerwerdaScotopicShiftIsAchromatic", () => {
        // 1. Arrange
        // [FERW1996] Equation (6): above the mesopic range k = 0 and only the
        // photopic colour remains; below it the scotopic part is added to every
        // channel alike
        const toneMap = new FerwerdaToneMap();
        const red = new ColorRgb(0.01, 0.0, 0.0);

        // Action
        const photopic = displayValueOf(toneMap, 1000.0, red);

        const scotopic = displayValueOf(toneMap, 0.001, red);

        // Assert
        expectGt(photopic.getR(), 0.0);
        expectEq(photopic.getG(), 0.0);
        expectEq(photopic.getB(), 0.0);
        expectGt(scotopic.getG(), 0.0);
        expectEq(scotopic.getG(), scotopic.getB());
        expectGt(scotopic.getR(), scotopic.getG());
    });
});
