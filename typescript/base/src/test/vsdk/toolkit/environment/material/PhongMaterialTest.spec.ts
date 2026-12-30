// Port of cpp/base/src/test/vsdk/toolkit/environment/material/PhongMaterialTest.cpp
import { describe, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PhongLobe } from "vsdk/toolkit/environment/material/PhongLobe.js";
import { PhongMaterial } from "vsdk/toolkit/environment/material/PhongMaterial.js";
import { ScatteringComponent } from "vsdk/toolkit/environment/material/ScatteringComponent.js";
import { Texture } from "vsdk/toolkit/environment/material/Texture.js";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectNe,
    expectTrue,
    expectFloatEq,
    expectGt,
    expectNear,
} from "../../GTestAssertions.js";
import { scatteringArithmetic } from "vsdk/toolkit/environment/material/ScatteringFrame.js";
import { SurfaceShadingPoint } from "vsdk/toolkit/environment/material/SurfaceShadingPoint.js";
import { UP, radicalInverse, unit } from "./PhongTestSupport.js";

function expectColor(r: number, g: number, b: number, color: ColorRgb): void {
    expectDoubleEq(r, color.getR());
    expectDoubleEq(g, color.getG());
    expectDoubleEq(b, color.getB());
}

function pointWithNormal(normal: Vector3Dd): SurfaceShadingPoint {
    return new SurfaceShadingPoint(normal, true, new Vector3Dd(), false);
}

describe("PhongMaterialTest", () => {
    it("ScatteredPowerAddsReflectionAndTransmissionByComponent", () => {
        // 1. Arrange
        const material = new PhongMaterial(
            "glass",
            new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.25, 0.25, 0.25), 10.0),
            new PhongLobe(new ColorRgb(0.125, 0.0, 0.0), new ColorRgb(0.0, 0.0, 0.0625), 300.0),
            null,
            null,
            true,
        );

        // Action
        const firstScatteredPower = material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);
        const secondScatteredPower = material.scatteredPower(
            ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE,
            null,
        );
        const thirdScatteredPower = material.scatteredPower(ScatteringComponent.TRANSMISSION_SPECULAR, null);
        const emittance = material.emittance(ScatteringComponent.ALL);

        // Assert
        expectColor(0.5, 0.5, 0.5, firstScatteredPower);
        expectColor(0.5 + 0.125, 0.5, 0.5, secondScatteredPower);
        expectColor(0.0, 0.0, 0.0625, thirdScatteredPower);
        expectColor(0.0, 0.0, 0.0, emittance);
        expectFalse(material.hasEmission());
        expectTrue(material.isSided());
        expectEq("glass", material.getName());
    });

    it("TextureReplacesTheDiffuseReflection", () => {
        // 1. Arrange
        const texel = [255, 0, 51];
        const texture = new Texture(1, 1, 3, texel);
        const material = new PhongMaterial(
            "painted",
            new PhongLobe(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0.25, 0.25, 0.25), 10.0),
            null,
            null,
            texture,
            false,
        );
        const coordinate = new Vector3Dd(0.5, 0.5, 0.0);

        // Action
        const textured = material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, coordinate);
        const expected = texture.evaluateColor(0.5, 0.5);
        const withGlossy = material.scatteredPower(
            ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY,
            coordinate,
        );
        const scatteredPower = material.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);

        // Assert
        expectColor(expected.getR(), expected.getG(), expected.getB(), textured);
        expectColor(expected.getR() + 0.25, expected.getG() + 0.25, expected.getB() + 0.25, withGlossy);
        expectColor(0.0, 0.0, 0.0, scatteredPower);
    });

    it("EmittanceAndDeepCopy", () => {
        // 1. Arrange
        const light = new PhongMaterial(
            "lamp",
            null,
            null,
            new PhongLobe(new ColorRgb(10.0, 9.0, 8.0), new ColorRgb(0.0, 0.0, 0.0), 0.0),
            null,
            false,
        );

        // Action
        const lightEmittance = light.emittance(ScatteringComponent.DIFFUSE);
        const scatteredPower = light.scatteredPower(ScatteringComponent.REFLECTION_DIFFUSE, null);

        const copy = light.copy();

        // Assert
        const phongCopy = copy as PhongMaterial;
        expectColor(10.0, 9.0, 8.0, lightEmittance);
        expectColor(0.0, 0.0, 0.0, scatteredPower);
        expectNe(light.getEmission(), phongCopy.getEmission());

        // Action
        const phongCopyEmittance = phongCopy.emittance(ScatteringComponent.DIFFUSE);

        // Assert
        expectColor(10.0, 9.0, 8.0, phongCopyEmittance);
        expectEq("lamp", phongCopy.getName());

        // Action
        const translated = phongCopy.translate(null);

        // Assert
        expectEq(copy, translated);
    });

    it("SampledScatteringDensityMatchesScatteringDensity", () => {
        // 1. Arrange
        const point = pointWithNormal(UP);
        const inDirection = unit(0.3, 0.2, 0.9);
        const all =
            ScatteringComponent.REFLECTION_DIFFUSE |
            ScatteringComponent.REFLECTION_GLOSSY |
            ScatteringComponent.TRANSMISSION_GLOSSY;
        let produced = 0;

        // Action
        const glass = new PhongMaterial(
            "glass",
            new PhongLobe(new ColorRgb(0.3, 0.3, 0.3), new ColorRgb(0.2, 0.2, 0.2), 30.0),
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null,
            null,
            false,
            1.5,
            0.0,
        );
        const air = new PhongMaterial("air", null, null, null, null, false);

        // Assert
        expectFloatEq(1.5, glass.getRefractionIndex());
        expectFloatEq(1.0, air.getRefractionIndex());

        for (let i = 0; i < 512; i++) {
            // 1. Arrange
            const sampled = [0];
            const out = glass.scatteringSample(
                point,
                air,
                glass,
                inDirection,
                false,
                all,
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
            glass.scatteringDensity(point, air, glass, inDirection, out, all, density, survival);

            // Assert
            expectNear(sampled[0]!, density[0]!, 1e-4 * (1.0 + density[0]!));
            expectNear(0.3 + 0.2 + 0.4, survival[0]!, 1e-6);
        }

        // Assert
        expectGt(produced, 300);
    });

    it("GeometricRefractionIndexKeepsTheNormalIncidenceReflectance", () => {
        // 1. Arrange
        const metal = new PhongMaterial(
            "metal",
            null,
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null,
            null,
            false,
            2.0,
            1.0,
        );
        const glass = new PhongMaterial(
            "glass",
            null,
            new PhongLobe(new ColorRgb(0.0, 0.0, 0.0), new ColorRgb(0.4, 0.4, 0.4), 30.0),
            null,
            null,
            false,
            1.5,
            0.0,
        );
        const opaque = new PhongMaterial("opaque", null, null, null, null, false, 2.0, 1.0);

        // Action
        const metalIndex = metal.getGeometricRefractionIndex();
        const glassIndex = glass.getGeometricRefractionIndex();
        const opaqueIndex = opaque.getGeometricRefractionIndex();

        // Assert: |n - 1|^2 / |n + 1|^2 = 2 / 10 for n = 2 + i
        const root = Math.sqrt(0.2);
        expectDoubleEq((1.0 + root) / (1.0 - root), metalIndex);
        const reflectance = ((metalIndex - 1.0) * (metalIndex - 1.0)) / ((metalIndex + 1.0) * (metalIndex + 1.0));
        expectNear(0.2, reflectance, 1e-12);
        expectNear(1.5, glassIndex, 1e-12);
        expectDoubleEq(1.0, opaqueIndex);
    });

    it("ComponentsSumToTheWholeEvaluation", () => {
        // 1. Arrange
        const material = new PhongMaterial(
            "plastic",
            new PhongLobe(new ColorRgb(0.5, 0.4, 0.3), new ColorRgb(0.2, 0.2, 0.2), 8.0),
            null,
            null,
            null,
            false,
        );
        const point = pointWithNormal(UP);
        const inDirection = unit(0.2, 0.0, 1.0);
        const out = unit(0.25, 0.05, 1.0);
        const parts: ColorRgb[] = new Array<ColorRgb>(6);

        // Action
        const sum = material.scatteringEvaluateComponents(
            point,
            null,
            null,
            inDirection,
            out,
            ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY,
            parts,
        );
        const whole = material.scatteringEvaluate(
            point,
            null,
            null,
            inDirection,
            out,
            ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.REFLECTION_GLOSSY,
        );

        // Assert
        expectNear(whole.getR(), sum.getR(), 1e-12);
        expectNear(0.5 / Math.PI, parts[0]!.getR(), 1e-12);
        expectEq(0.0, parts[2]!.getR());
    });

    it("DiffuseEmission", () => {
        // 1. Arrange
        const lamp = new PhongMaterial(
            "lamp",
            null,
            null,
            new PhongLobe(new ColorRgb(10.0, 10.0, 10.0), new ColorRgb(0.0, 0.0, 0.0), 0.0),
            null,
            false,
        );
        const point = pointWithNormal(UP);
        const density = [0];

        // Action
        const radiance = lamp.emissionEvaluate(point, unit(0.0, 0.6, 0.8), ScatteringComponent.DIFFUSE, density);

        // Assert
        expectNear(10.0 / Math.PI, radiance.getR(), 1e-5);
        expectNear(0.8 / Math.PI, density[0]!, 1e-6);

        // Action
        const emission = lamp.emissionEvaluate(point, unit(0.0, 0.6, -0.8), ScatteringComponent.DIFFUSE, density);
        const sampledRadiance: ColorRgb[] = [new ColorRgb()];
        const out = lamp.emissionSample(point, ScatteringComponent.DIFFUSE, 0.25, 0.5, sampledRadiance, density);

        // Assert
        expectEq(0.0, emission.getR());
        expectNear(scatteringArithmetic.dot(out, UP) / Math.PI, density[0]!, 1e-6);
        expectNear(radiance.getR(), sampledRadiance[0]!.getR(), 1e-12);
    });
});
