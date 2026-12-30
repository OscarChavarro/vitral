// Port of cpp/base/src/test/vsdk/toolkit/render/shaders/LightingShaderIndirectIlluminationTest.cpp
import { describe, it } from "vitest";
import { expectGt, expectNear } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { AmbientLight } from "vsdk/toolkit/environment/light/AmbientLight.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { IndirectIlluminationModelUtil } from "vsdk/toolkit/environment/material/IndirectIlluminationModelUtil.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { PreparedSimpleScene } from "vsdk/toolkit/environment/scene/PreparedSimpleScene.js";
import type { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SurfaceAppearance } from "vsdk/toolkit/environment/scene/SurfaceAppearance.js";
import { TraceWorkspace } from "vsdk/toolkit/render/TraceWorkspace.js";
import { IndirectIlluminationSelector } from "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.js";
import { CookTorranceShader } from "vsdk/toolkit/render/shaders/CookTorranceShader.js";
import { PhongShader } from "vsdk/toolkit/render/shaders/PhongShader.js";
import type { Shader } from "vsdk/toolkit/render/shaders/Shader.js";

class Fixture {
    public readonly ambient: AmbientLight = new AmbientLight(new ColorRgb(0.25, 0.5, 1.0));
    public readonly point: PointLight = new PointLight(new Vector3Dd(0, 0, 10), new ColorRgb(1, 1, 1));
    public readonly lights: ArrayList<Light> = new ArrayList<Light>();
    public readonly noBodies: ArrayList<SimpleBody> = new ArrayList<SimpleBody>();
    public readonly hit: RayHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
    public material: SimpleMaterial = new SimpleMaterial();
    public readonly workspace: TraceWorkspace = new TraceWorkspace();

    public constructor() {
        this.lights.add(this.ambient);
        this.lights.add(this.point);
        this.hit.setPoint(new Vector3Dd(0, 0, 0));
        this.hit.setNormal(new Vector3Dd(0, 0, 1));
        this.material = this.material.withAmbient(new ColorRgb(0.2, 0.4, 0.6)).withDiffuse(new ColorRgb(0.5, 0.5, 0.5));
    }

    public shade(shader: Shader): ColorRgb {
        return shader
            .shadeLocal(
                this.hit,
                0,
                0,
                1,
                this.lights,
                new PreparedSimpleScene(this.noBodies),
                new SurfaceAppearance(this.material),
                this.workspace,
            )
            .color();
    }
}

describe("LightingShaderIndirectIlluminationTest", () => {
    it("given_noIndirectIllumination_when_shading_then_ambientTermIsRemoved", () => {
        // 1. Arrange
        const fixture: Fixture = new Fixture();
        const withAmbient: PhongShader = new PhongShader();
        const withoutAmbient: PhongShader = new PhongShader(
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.NONE),
        );

        // Action
        const lit: ColorRgb = fixture.shade(withAmbient);
        const unlit: ColorRgb = fixture.shade(withoutAmbient);

        // Assert
        // The constant ambient term is the ambient coefficient times the ambient emission
        expectNear(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
        expectNear(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
        expectNear(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
        expectGt(unlit.r(), 0.0);
    });

    it("given_cookTorranceWithoutIndirect_when_shading_then_ambientTermIsRemoved", () => {
        // 1. Arrange
        const fixture: Fixture = new Fixture();
        const withAmbient: CookTorranceShader = new CookTorranceShader(false, false);
        const withoutAmbient: CookTorranceShader = new CookTorranceShader(
            false,
            false,
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.NONE),
        );

        // Action
        const lit: ColorRgb = fixture.shade(withAmbient);
        const unlit: ColorRgb = fixture.shade(withoutAmbient);

        // Assert
        expectNear(0.2 * 0.25, lit.r() - unlit.r(), 1e-12);
        expectNear(0.4 * 0.5, lit.g() - unlit.g(), 1e-12);
        expectNear(0.6 * 1.0, lit.b() - unlit.b(), 1e-12);
    });
});
