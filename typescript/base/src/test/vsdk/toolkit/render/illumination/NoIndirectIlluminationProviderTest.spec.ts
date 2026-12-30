// Port of cpp/base/src/test/vsdk/toolkit/render/illumination/NoIndirectIlluminationProviderTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { AmbientLight } from "vsdk/toolkit/environment/light/AmbientLight.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import type { IndirectIlluminationProvider } from "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.js";
import { IndirectIlluminationQuery } from "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.js";
import { NoIndirectIlluminationProvider } from "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.js";

describe("NoIndirectIlluminationProviderTest", () => {
    it("given_ambientLight_when_evaluating_then_irradianceIsBlack", () => {
        // 1. Arrange
        const ambient: AmbientLight = new AmbientLight(new ColorRgb(1, 1, 1));
        const lights: ArrayList<Light | null> = new ArrayList<Light | null>();
        lights.add(ambient);
        const hit: RayHit = new RayHit();
        const material: SimpleMaterial = new SimpleMaterial();
        const provider: NoIndirectIlluminationProvider = new NoIndirectIlluminationProvider();

        // Action
        const irradiance: ColorRgb = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material),
        );
        const copy: IndirectIlluminationProvider = provider.copy();

        // Assert
        expectEq(0.0, irradiance.r());
        expectEq(0.0, irradiance.g());
        expectEq(0.0, irradiance.b());
        expectFalse(provider.includesDirectDiffuse());
        expectEq("noIndirectIllumination", copy.getName());
    });
});
