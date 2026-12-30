// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/PreparedSimpleSceneTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGt, expectNear, expectTrue } from "../../GTestAssertions.js";
import { VSDK } from "vsdk/toolkit/common/VSDK.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { RayQueryWorkspace } from "vsdk/toolkit/environment/geometry/RayQueryWorkspace.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { PreparedSimpleScene } from "vsdk/toolkit/environment/scene/PreparedSimpleScene.js";
import { SceneIndexMethod } from "vsdk/toolkit/environment/scene/SceneIndexMethod.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";

function createBody(geometry: Geometry, position: Vector3Dd): SimpleBody {
    const body = new SimpleBody();
    body.setGeometry(geometry);
    body.setPosition(position);
    body.setRotation(new Matrix4x4d());
    body.setRotationInverse(new Matrix4x4d());
    body.setMaterial(new SimpleMaterial());
    return body;
}

/** A grid of spheres and boxes, two of them at the same place */
function fillScene(scene: SimpleScene): void {
    for (let x = 0; x < 6; x++) {
        for (let y = 0; y < 6; y++) {
            const position = new Vector3Dd(3.0 * x, 3.0 * y, (x * 7 + y * 5) % 4);
            if ((x + y) % 2 === 0) {
                scene.addBody(createBody(new Sphere(1.0), position));
            } else {
                scene.addBody(createBody(new Box(1.5, 1.5, 1.5), position));
            }
        }
    }
    scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(0, 0, 0)));
}

describe("PreparedSimpleSceneTest", () => {
    it("given_everyIndexMethod_when_queryingRays_then_hitsAreTheSame", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        fillScene(scene);
        const linear = new PreparedSimpleScene(scene.getSimpleBodies());
        const tree = new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.WALD2007_BINNED_SAH);
        const grid = new PreparedSimpleScene(scene.getSimpleBodies(), SceneIndexMethod.VOXEL_GRID);
        const workspace = new RayQueryWorkspace();
        const candidate = new RayHit(RayHit.DETAIL_NONE, false);
        let hits = 0;

        for (let i = 0; i < 40; i++) {
            for (let j = 0; j < 40; j++) {
                const ray = new Ray(new Vector3Dd(7, 8, 20), new Vector3Dd(-9 + 0.45 * i, -9 + 0.45 * j, -19));
                const a = new RayHit(RayHit.DETAIL_NONE, false);
                const b = new RayHit(RayHit.DETAIL_NONE, false);
                const c = new RayHit(RayHit.DETAIL_NONE, false);

                // Action
                const foundA = linear.closestHit(ray, VSDK.EPSILON, a, candidate, workspace);
                const foundB = tree.closestHit(ray, VSDK.EPSILON, b, candidate, workspace);
                const foundC = grid.closestHit(ray, VSDK.EPSILON, c, candidate, workspace);

                // Assert
                expectEq(foundA, foundB);
                expectEq(foundA, foundC);
                if (foundA) {
                    hits++;
                    expectEq(a.getInstanceIndex(), b.getInstanceIndex());
                    expectEq(a.getHitDistance(), b.getHitDistance());
                    expectEq(a.getInstanceIndex(), c.getInstanceIndex());
                    expectEq(a.getHitDistance(), c.getHitDistance());
                }
                expectEq(
                    linear.transmittance(ray, VSDK.EPSILON, 21.0, candidate, workspace, false),
                    tree.transmittance(ray, VSDK.EPSILON, 21.0, candidate, workspace, false),
                );
            }
        }
        expectGt(hits, 400);
    });

    it("given_placedBody_when_resolvingItsHit_then_itHasObjectPointSideAndMaterial", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(50, 0, 0)));
        scene.addBody(createBody(new Sphere(2.0), new Vector3Dd(0, 0, 10)));
        const prepared = new PreparedSimpleScene(scene.getSimpleBodies());
        const workspace = new RayQueryWorkspace();
        const candidate = new RayHit(RayHit.DETAIL_NONE, false);
        const first = new RayHit(RayHit.DETAIL_NONE, false);
        const surface = new RayHit();
        const ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1));

        // Action
        const found = prepared.closestHit(ray, VSDK.EPSILON, first, candidate, workspace);
        expectTrue(found);
        prepared.resolveSurface(
            ray.withT(first.getHitDistance()),
            first,
            RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL,
            surface,
        );

        // Assert
        expectEq(1, surface.getInstanceIndex());
        expectNear(8, surface.getPoint().z(), 1e-12);
        expectNear(-2, surface.getObjectPoint().z(), 1e-12);
        expectTrue(surface.isFrontFacing());
        expectEq(
            scene.getSimpleBodies().get(1).getMaterial(),
            prepared.getAppearance(surface.getMaterialIndex()).getMaterial(),
        );
    });

    it("given_modifiedBody_when_askingIfUpToDate_then_itIsNot", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        fillScene(scene);
        const prepared = new PreparedSimpleScene(scene.getSimpleBodies());

        // Action
        const before = prepared.isUpToDate(scene.getSimpleBodies());
        scene
            .getSimpleBodies()
            .get(3)
            .setPosition(new Vector3Dd(1, 2, 3));
        const after = prepared.isUpToDate(scene.getSimpleBodies());

        // Assert
        expectTrue(before);
        expectFalse(after);
    });
});
