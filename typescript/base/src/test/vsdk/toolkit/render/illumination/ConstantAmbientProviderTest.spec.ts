// Port of cpp/base/src/test/vsdk/toolkit/render/illumination/ConstantAmbientProviderTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { AmbientLight } from "vsdk/toolkit/environment/light/AmbientLight.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { ConstantAmbientProvider } from "vsdk/toolkit/render/illumination/ConstantAmbientProvider.js";
import { IndirectIlluminationQuery } from "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.js";
import { IndirectIlluminationReflectance } from "vsdk/toolkit/render/illumination/IndirectIlluminationReflectance.js";

describe("ConstantAmbientProviderTest", () => {
    it("given_ambientAndPointLights_when_evaluating_then_sumsOnlyTheAmbientEmissions", () => {
        // 1. Arrange
        const ambient1: AmbientLight = new AmbientLight(new ColorRgb(0.1, 0.2, 0.3));
        const point: PointLight = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(5, 5, 5));
        const ambient2: AmbientLight = new AmbientLight(new ColorRgb(0.25, 0.5, 0.75));
        const lights: ArrayList<Light | null> = new ArrayList<Light | null>();
        lights.add(ambient1);
        lights.add(point);
        lights.add(ambient2);
        const hit: RayHit = new RayHit();
        const material: SimpleMaterial = new SimpleMaterial();
        const provider: ConstantAmbientProvider = new ConstantAmbientProvider();

        // Action
        const irradiance: ColorRgb = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material),
        );

        // Assert
        expectDoubleEq(0.35, irradiance.r());
        expectDoubleEq(0.7, irradiance.g());
        expectDoubleEq(1.05, irradiance.b());
        expectEq(IndirectIlluminationReflectance.AMBIENT_COEFFICIENT, provider.getReflectance());
        expectFalse(provider.includesDirectDiffuse());
        expectEq("constantAmbient", provider.getName());
    });

    it("given_noAmbientLights_when_evaluating_then_irradianceIsBlack", () => {
        // 1. Arrange
        const point: PointLight = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(1, 1, 1));
        const lights: ArrayList<Light | null> = new ArrayList<Light | null>();
        lights.add(point);
        lights.add(null);
        const hit: RayHit = new RayHit();
        const provider: ConstantAmbientProvider = new ConstantAmbientProvider();

        // Action
        const irradiance: ColorRgb = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), null),
        );

        // Assert
        expectEq(0.0, irradiance.r());
        expectEq(0.0, irradiance.g());
        expectEq(0.0, irradiance.b());
    });
});
