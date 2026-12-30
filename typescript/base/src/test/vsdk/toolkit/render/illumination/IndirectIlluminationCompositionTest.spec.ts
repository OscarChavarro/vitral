// Port of cpp/base/src/test/vsdk/toolkit/render/illumination/IndirectIlluminationCompositionTest.cpp
import { describe, expect, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { AmbientLight } from "vsdk/toolkit/environment/light/AmbientLight.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { ConstantAmbientProvider } from "vsdk/toolkit/render/illumination/ConstantAmbientProvider.js";
import { IndirectIlluminationComposition } from "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.js";
import { IndirectIlluminationProvider } from "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.js";
import { IndirectIlluminationQuery } from "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.js";
import { IndirectIlluminationReflectance } from "vsdk/toolkit/render/illumination/IndirectIlluminationReflectance.js";
import { NoIndirectIlluminationProvider } from "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.js";

/**
A scheme scattered by the diffuse reflectance that carries the direct
diffuse transport, as a complete radiosity solution would
*/
class UniformDiffuseSolution extends IndirectIlluminationProvider {
    public evaluateIrradiance(_query: IndirectIlluminationQuery): ColorRgb {
        return new ColorRgb(0.5, 0.5, 0.5);
    }
    public getReflectance(): IndirectIlluminationReflectance {
        return IndirectIlluminationReflectance.DIFFUSE_REFLECTANCE;
    }
    public includesDirectDiffuse(): boolean {
        return true;
    }
    public getName(): string {
        return "uniformDiffuseSolution";
    }
    public copy(): IndirectIlluminationProvider {
        return new UniformDiffuseSolution();
    }
}

describe("IndirectIlluminationCompositionTest", () => {
    it("given_severalSchemes_when_evaluating_then_addsTheirScatteredIrradiance", () => {
        // 1. Arrange
        const ambient: AmbientLight = new AmbientLight(new ColorRgb(0.5, 1.0, 0.25));
        const lights: ArrayList<Light | null> = new ArrayList<Light | null>();
        lights.add(ambient);
        const hit: RayHit = new RayHit();
        let material: SimpleMaterial = new SimpleMaterial();
        material = material.withAmbient(new ColorRgb(0.2, 0.4, 0.8)).withDiffuse(new ColorRgb(1.0, 0.5, 0.0));
        const composition: IndirectIlluminationComposition = new IndirectIlluminationComposition();
        composition.add(new ConstantAmbientProvider());
        composition.add(new NoIndirectIlluminationProvider());
        composition.add(new UniformDiffuseSolution());
        const query: IndirectIlluminationQuery = new IndirectIlluminationQuery(
            lights,
            hit,
            new Vector3Dd(0, 0, 1),
            material,
        );

        // Action
        const contribution: ColorRgb = composition.evaluateContribution(query);

        // Assert
        // ambient coefficient * ambient emission + 0 + diffuse * 0.5
        expectDoubleEq(0.2 * 0.5 + 1.0 * 0.5, contribution.r());
        expectDoubleEq(0.4 * 1.0 + 0.5 * 0.5, contribution.g());
        expectDoubleEq(0.8 * 0.25, contribution.b());
        expectTrue(composition.includesDirectDiffuse());
    });

    it("given_composition_when_copying_then_copyOwnsItsProviders", () => {
        // 1. Arrange
        let original: IndirectIlluminationComposition | null = new IndirectIlluminationComposition();
        original.add(new ConstantAmbientProvider());
        const assigned: IndirectIlluminationComposition = new IndirectIlluminationComposition();
        assigned.add(new NoIndirectIlluminationProvider());

        // Action
        const copy: IndirectIlluminationComposition = new IndirectIlluminationComposition(original);
        assigned.assign(original);
        original = null;

        // Assert
        expect(copy.size()).toBe(1);
        expectEq("constantAmbient", copy.get(0).getName());
        expect(assigned.size()).toBe(1);
        expectEq("constantAmbient", assigned.get(0).getName());
        expectFalse(copy.includesDirectDiffuse());
    });

    it("given_emptyComposition_when_evaluating_then_contributesNothing", () => {
        // 1. Arrange
        const ambient: AmbientLight = new AmbientLight(new ColorRgb(1, 1, 1));
        const lights: ArrayList<Light | null> = new ArrayList<Light | null>();
        lights.add(ambient);
        const hit: RayHit = new RayHit();
        const material: SimpleMaterial = new SimpleMaterial();
        const composition: IndirectIlluminationComposition = new IndirectIlluminationComposition();

        // Action
        const contribution: ColorRgb = composition.evaluateContribution(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material),
        );

        // Assert
        expectEq(0.0, contribution.r());
        expectEq(0.0, contribution.g());
        expectEq(0.0, contribution.b());
        expectFalse(composition.includesDirectDiffuse());
    });
});
