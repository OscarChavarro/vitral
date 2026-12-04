// Port of cpp/base/src/test/vsdk/toolkit/environment/material/PhongLobeTest.cpp
import { describe, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { PhongLobe } from "vsdk/toolkit/environment/material/PhongLobe.js";
import { ScatteringComponent } from "vsdk/toolkit/environment/material/ScatteringComponent.js";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectTrue,
    expectGt,
    expectLt,
    expectNear,
} from "../../GTestAssertions.js";
import { ScatteringFrame, scatteringArithmetic } from "vsdk/toolkit/environment/material/ScatteringFrame.js";
import { UP, radicalInverse, unit } from "./PhongTestSupport.js";

function expectColor(r: number, g: number, b: number, color: ColorRgb): void {
    expectDoubleEq(r, color.getR());
    expectDoubleEq(g, color.getG());
    expectDoubleEq(b, color.getB());
}

describe("PhongLobeTest", () => {
    it("NonDiffuseColorIsGlossyBelowTheSpecularThreshold", () => {
        // Action
        const glossy = new PhongLobe(new ColorRgb(0.5, 0.25, 0.125), new ColorRgb(0.1, 0.2, 0.3), 249.99);

        // Assert
        expectFalse(glossy.isSpecular());

        // Action
        const firstIntegral = glossy.integrated(ScatteringComponent.DIFFUSE);
        const secondIntegral = glossy.integrated(ScatteringComponent.GLOSSY);
        const thirdIntegral = glossy.integrated(ScatteringComponent.SPECULAR);
        const fourthIntegral = glossy.integrated(ScatteringComponent.ALL);

        // Assert
        expectColor(0.5, 0.25, 0.125, firstIntegral);
        expectColor(0.1, 0.2, 0.3, secondIntegral);
        expectColor(0.0, 0.0, 0.0, thirdIntegral);
        expectColor(0.5 + 0.1, 0.25 + 0.2, 0.125 + 0.3, fourthIntegral);
    });

    it("NonDiffuseColorIsSpecularFromTheThresholdOn", () => {
        // Action
        const specular = new PhongLobe(
            new ColorRgb(0.5, 0.25, 0.125),
            new ColorRgb(0.1, 0.2, 0.3),
            PhongLobe.LOWEST_SPECULAR_EXPONENT,
        );

        // Assert
        expectTrue(specular.isSpecular());

        // Action
        const firstIntegral = specular.integrated(ScatteringComponent.GLOSSY);
        const secondIntegral = specular.integrated(ScatteringComponent.SPECULAR);
        const thirdIntegral = specular.integrated(ScatteringComponent.NONE);

        // Assert
        expectColor(0.0, 0.0, 0.0, firstIntegral);
        expectColor(0.1, 0.2, 0.3, secondIntegral);
        expectColor(0.0, 0.0, 0.0, thirdIntegral);
    });

    it("PureDiffuseEvaluatesToKdOverPiAndReflectsKd", () => {
        // 1. Arrange
        const lobe = new PhongLobe(new ColorRgb(0.6, 0.3, 0.15), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        const inDirection = unit(0.2, 0.1, 1.0);
        // Integrated reflectance: E[f cos / p] over cosine samples
        const frame = new ScatteringFrame(UP);
        let sum = 0.0;
        const n = 4096;

        // Action
        const above = lobe.reflectionEvaluate(inDirection, unit(0.5, 0.5, 0.7), UP, ScatteringComponent.ALL);
        const below = lobe.reflectionEvaluate(inDirection, unit(0.5, 0.5, -0.7), UP, ScatteringComponent.ALL);
        for (let i = 0; i < n; i++) {
            const density = [0];
            const out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), density);
            sum +=
                (lobe.reflectionEvaluate(inDirection, out, UP, ScatteringComponent.ALL).getR() *
                    scatteringArithmetic.dot(out, UP)) /
                density[0]!;
        }

        // Assert
        expectNear(0.6 / Math.PI, above.getR(), 1e-12);
        expectEq(0.0, below.getR());
        expectNear(0.6, sum / n, 1e-3);
    });

    it("GlossyEvaluationAndSamplingUseTheirOwnNormalizations", () => {
        // 1. Arrange
        // Evaluation peaks at Ks (Ns + 2) / (2 pi); the sampled density at (Ns + 1) / (2 pi)
        const ns = 20.0;
        const lobe = new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.5, 0.5, 0.5), ns);
        const inDirection = UP;
        const density = [0];
        const survival = [0];
        // The density integrates to 1 over the hemisphere (cosine-sampled estimate)
        const frame = new ScatteringFrame(UP);
        let integral = 0.0;
        const n = 1 << 16;

        // Action
        const peak = lobe.reflectionEvaluate(inDirection, UP, UP, ScatteringComponent.GLOSSY);
        lobe.reflectionDensity(inDirection, UP, UP, ScatteringComponent.GLOSSY, density, survival);

        // Assert
        expectNear((0.5 * (ns + 2.0)) / (2.0 * Math.PI), peak.getR(), 1e-5);
        expectNear((ns + 1.0) / (2.0 * Math.PI), density[0]!, 1e-4);
        expectNear(0.5, survival[0]!, 1e-7);

        // Action
        for (let i = 0; i < n; i++) {
            const cosineDensity = [0];
            const out = frame.sampleCosine((i + 0.5) / n, radicalInverse(i), cosineDensity);
            lobe.reflectionDensity(inDirection, out, UP, ScatteringComponent.GLOSSY, density, survival);
            integral += density[0]! / cosineDensity[0]!;
        }

        // Assert
        expectNear(1.0, integral / n, 2e-2);
    });

    it("SampledDensityMatchesTheIndependentDensity", () => {
        // 1. Arrange
        const mixture = new PhongLobe(new ColorRgb(0.4, 0.3, 0.2), new ColorRgb(0.2, 0.2, 0.2), 12.0);
        const inDirection = unit(0.4, -0.3, 0.8);
        let produced = 0;

        for (let i = 0; i < 512; i++) {
            const sampled = [0];
            const out = mixture.reflectionSample(
                inDirection,
                UP,
                false,
                ScatteringComponent.ALL,
                (i + 0.5) / 512.0,
                radicalInverse(i),
                sampled,
            );
            if (sampled[0] === 0.0) {
                continue;
            }
            produced++;
            const density = [0];
            const survival = [0];

            // Action
            mixture.reflectionDensity(inDirection, out, UP, ScatteringComponent.ALL, density, survival);

            // Assert
            expectNear(sampled[0]!, density[0]!, 1e-4 * (1.0 + density[0]!));
        }

        // Assert
        expectGt(produced, 400);
    });

    it("RouletteAbsorbsAndDisabledComponentsSampleNothing", () => {
        // 1. Arrange
        const lobe = new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        const inDirection = UP;
        const density = [0];
        // Zero power lobe
        const black = new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0), 0.0);

        // Action
        // Survival probability 0.3: a first variate above it is absorbed
        lobe.reflectionSample(inDirection, UP, true, ScatteringComponent.ALL, 0.5, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);

        // Action
        // Below it the direction survives and the density is not divided by the survival
        const out = lobe.reflectionSample(inDirection, UP, true, ScatteringComponent.ALL, 0.15, 0.5, density);

        // Assert
        expectNear((0.3 * scatteringArithmetic.dot(out, UP)) / Math.PI, density[0]!, 1e-6);

        // Action
        // Requested component absent: nothing scattered
        lobe.reflectionSample(inDirection, UP, false, ScatteringComponent.GLOSSY, 0.1, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);

        // Action
        black.reflectionSample(inDirection, UP, false, ScatteringComponent.ALL, 0.1, 0.5, density);

        // Assert
        expectEq(0.0, density[0]);
    });

    it("DiffuseTransmissionCrossesTheSurface", () => {
        // 1. Arrange
        const lobe = new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.0, 0.0, 0.0), 0.0);
        const inDirection = UP;

        // Action
        const firstTransmission = lobe.transmissionEvaluate(
            1.0,
            1.5,
            inDirection,
            unit(0.1, 0.0, -1.0),
            UP,
            ScatteringComponent.ALL,
        );
        const secondTransmission = lobe.transmissionEvaluate(
            1.0,
            1.5,
            inDirection,
            unit(0.1, 0.0, 1.0),
            UP,
            ScatteringComponent.ALL,
        );
        const density = [0];
        const out = lobe.transmissionSample(
            1.0,
            1.5,
            inDirection,
            UP,
            false,
            ScatteringComponent.ALL,
            0.3,
            0.6,
            density,
        );
        const independent = [0];
        const survival = [0];
        lobe.transmissionDensity(1.0, 1.5, inDirection, out, UP, ScatteringComponent.ALL, independent, survival);

        // Assert
        expectNear(0.5 / Math.PI, firstTransmission.getR(), 1e-12);
        expectEq(0.0, secondTransmission.getR());
        expectLt(scatteringArithmetic.dot(out, UP), 0.0);
        expectNear(density[0]!, -independent[0]!, 1e-6); // RenderPark's diffuse transmission density is negative
    });
});
