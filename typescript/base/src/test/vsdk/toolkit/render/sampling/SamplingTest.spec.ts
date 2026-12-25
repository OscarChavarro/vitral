// Port of cpp/base/src/test/vsdk/toolkit/render/sampling/SamplingTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGe, expectGt, expectLe } from "../../GTestAssertions.js";
import { MultipleImportanceSampling } from "vsdk/toolkit/render/sampling/MultipleImportanceSampling.js";
import { PathVertex } from "vsdk/toolkit/render/sampling/PathVertex.js";
import { WeightedChoice } from "vsdk/toolkit/render/sampling/WeightedChoice.js";

describe("SamplingTest", () => {
    it("given_weights_when_sampling_then_theChoiceFollowsThemAndTheVariateIsRescaled", () => {
        const choice = new WeightedChoice();
        choice.add(1.0);
        choice.add(3.0);
        let count = 0;
        for (let i = 0; i < 1000; i++) {
            const x: number[] = [(i + 0.5) / 1000.0];
            const probability: number[] = [0.0];
            const chosen = choice.sample(x, probability);
            count += chosen;
            expectDoubleEq(chosen === 0 ? 0.25 : 0.75, probability[0]!);
            expectGe(x[0]!, -1e-12);
            expectLe(x[0]!, 1.0 + 1e-12);
        }
        expectEq(750, count);
    });

    it("given_noElements_when_sampling_then_nothingIsChosen", () => {
        const choice = new WeightedChoice();
        const x: number[] = [0.5];
        const probability: number[] = [7.0];
        expectEq(-1, choice.sample(x, probability));
        expectDoubleEq(0.5, x[0]!);
        expectDoubleEq(7.0, probability[0]!);
    });

    it("given_twoTechniques_when_weighting_then_theWeightsAddToOne", () => {
        const light = MultipleImportanceSampling.power(4 * 0.2);
        const bsdf = MultipleImportanceSampling.power(1 * 0.6);
        expectDoubleEq(
            1.0,
            MultipleImportanceSampling.weight(light, bsdf) + MultipleImportanceSampling.weight(bsdf, light),
        );
        expectGt(MultipleImportanceSampling.weight(light, bsdf), 0.5);
    });

    it("given_aVertexReached_when_goingBack_then_densitiesUseTheSameGeometry", () => {
        const vertex = new PathVertex();
        vertex.arrive(0.5, 0.8, 0.4, 4.0);
        expectDoubleEq(0.08, vertex.getGeometricFactor());
        expectDoubleEq(0.05, vertex.getPdfFromPrev());
        // With one direction density for both ways, only the cosine changes
        expectDoubleEq(PathVertex.areaDensity(0.5, 0.8, 4.0), vertex.previousAreaDensity(0.5, 0.4));
    });
});
