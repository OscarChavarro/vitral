// Port of cpp/base/src/test/vsdk/toolkit/io/geometry/mit/ReaderMitSceneTest.cpp
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import {
    expectDoubleEq,
    expectEq,
    expectGt,
    expectNear,
    expectThrow,
    expectTrue,
    expectFalse,
    expectLe,
    expectLt,
    expectNe,
    expectGe,
} from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { Exception } from "@vitral/base/java/lang/Exception";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { BlobSolid } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/BlobSolid";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import { Ray } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Ray";
import { RayHit } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RayHit";
import { HeightFieldSolid } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { ReaderMitScene } from "../../../../../../main/vsdk/toolkit/io/geometry/mit/ReaderMitScene.js";
import { TEMP_DIR, VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { CubeMapBackground } from "@vitral/base/vsdk/toolkit/environment/background/CubeMapBackground";
import { SphereMapBackground } from "@vitral/base/vsdk/toolkit/environment/background/SphereMapBackground";
import { QuadMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/QuadMesh";
import { Box } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Box";
import { Cone } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Cone";
import { Prism } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Prism";
import { Torus } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Torus";
import { PolyhedralBoundedSolid } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid";
import { CsgBody } from "@vitral/base/vsdk/toolkit/environment/scene/csg/CsgBody";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { GeometryBounds } from "@vitral/base/vsdk/toolkit/environment/geometry/element/GeometryBounds";
import { RayBoundary } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RayBoundary";
import { RayCrossingQuery } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RayCrossingQuery";
import { RayFirstHitStatus } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RayFirstHitStatus";
import { RaySolidClassification } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RaySolidClassification";
import { RaySolidQueryStatus } from "@vitral/base/vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus";
import { PlanarHalfSpace } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace";
import { PolynomialSurface } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/PolynomialSurface";
import { CsgBodyEvaluator } from "@vitral/base/vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator";
import { BezierPatchSubdivision } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/BezierPatchSubdivision";
import { SubdividedBezierPatch } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch";

/** Reads the scene of the lines, written as a file of the temporary folder. */
function readLines(name: string, lines: string): SimpleScene {
    const path = TEMP_DIR + name;
    fs.writeFileSync(path, lines);
    try {
        const scene = new SimpleScene();
        new ReaderMitScene().importEnvironment(path, scene);
        return scene;
    } finally {
        fs.rmSync(path);
    }
}

/** Expects each of the scenes to be rejected. */
function expectRejected(name: string, scenes: string[]): void {
    const path = TEMP_DIR + name;
    for (let i = 0; i < scenes.length; ++i) {
        fs.writeFileSync(path, scenes[i]!);
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action / Assert
        expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
    }
    fs.rmSync(path);
}

describe("ReaderMitSceneTest", () => {
    it("HeightfieldSceneReadsAltimetryRelativeToTheScene", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();
        // Straight down onto the grid centre (local 32, 32) lands on its height.
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/heightfield_terrain.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        const terrainGeometry = bodies.get(0).getGeometry();
        const terrain = terrainGeometry as HeightFieldSolid;
        expectEq(2, bodies.size());
        expectTrue(terrainGeometry instanceof HeightFieldSolid);
        expectEq(65, terrain.getColumnCount());
        expectDoubleEq(0.6, terrain.getMinimum().y());

        // Action
        const isHit = bodies
            .get(0)
            .doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(0, 0, 10), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        expectTrue(isHit);
        expectNear(10 - 0.15 * terrain.getHeight(32, 32), hit.getHitDistance(), 1e-9);
        expectGt(hit.getNormal().z(), 0);
    });

    it("MalformedHeightfieldLinesAreRejected", () => {
        // 1. Arrange
        const altimetry = TEMP_DIR + "reader_mit_hf.alt";
        fs.writeFileSync(altimetry, "altimetry 2 2\n0 1\n1 2\n");
        const camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
        const bodies = [
            "heightfield\n",
            "heightfield missing.alt\n",
            "heightfield reader_mit_hf.alt water 3\n",
            "heightfield reader_mit_hf.alt level 1\n",
        ];
        const path = TEMP_DIR + "reader_mit_hf.ray";
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action / Assert
        for (let i = 0; i < 4; ++i) {
            fs.writeFileSync(path, camera + bodies[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Action
        fs.writeFileSync(path, camera + "heightfield reader_mit_hf.alt water 0.5\n");
        reader.importEnvironment(path, scene);
        fs.rmSync(path);
        fs.rmSync(altimetry);

        // Assert
        expectEq(1, scene.getSimpleBodies().size());
    });

    it("SphereMapIsReadAsTheActiveBackground", () => {
        const scene = new SimpleScene();
        new ReaderMitScene().importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/spheremap.ray", scene);
        const background = scene.getActiveBackground();
        expectTrue(background instanceof SphereMapBackground);
        if (background instanceof SphereMapBackground) {
            expectTrue(background.getImage().getXSize() === 512 && background.getImage().getYSize() === 512);
        }
    });

    it("ClassicPrimitivesRotationAndCubemapAreRead", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/object.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        const cube = bodies.get(1).getGeometry();
        expectEq(12, bodies.size());
        expectTrue(cube instanceof Box);
        expectDoubleEq(1.0, (cube as Box).getSize().x());
        expectDoubleEq(-2.0, bodies.get(1).getPosition().x());
        expectTrue(bodies.get(2).getGeometry() instanceof Cone);
        // `rotation 0 0.3 0` turns every later primitive about its own origin.
        expectGt(
            Math.abs(bodies.get(1).getRotation().get(0, 2)) + Math.abs(bodies.get(1).getRotation().get(2, 0)),
            0.1,
        );
        expectTrue(scene.getActiveBackground() instanceof CubeMapBackground);
        // The six cubemap faces are scene resources.
        expectEq(6, scene.getImages().size());
    });

    it("MeshPolyhedralAndTorusBodiesHaveRealHits", () => {
        // 1. Arrange
        const scenes = ["quadmesh_test.ray", "balls_featured_object.ray", "balls_torus.ray"];

        // Action / Assert
        for (let i = 0; i < 3; ++i) {
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            const path = VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/" + scenes[i]!;
            reader.importEnvironment(path, scene);
            const bodies = scene.getSimpleBodies();
            expectLe(2, bodies.size(), scenes[i]);
            const center = bodies.get(1);
            if (i === 0) expectTrue(center.getGeometry() instanceof QuadMesh);
            if (i === 1) expectTrue(center.getGeometry() instanceof PolyhedralBoundedSolid);
            if (i === 2) expectTrue(center.getGeometry() instanceof Torus);
            // Every object sits at the origin and is hit from above.
            const height = i === 2 ? 0.13 : 0.0;
            const hit = new RayHit(RayHit.DETAIL_POINT, false);
            const origin = i === 2 ? new Vector3Dd(0.36, 0, 5) : new Vector3Dd(0, 0, 5);
            expectTrue(center.doIntersectionFirstHit(new Ray(origin, new Vector3Dd(0, 0, -1)), hit), scenes[i]);
            expectLt(hit.getHitDistance(), 5.0, scenes[i]);
            if (i === 2) expectNear(5 - height, hit.getHitDistance(), 1e-6);
        }
    });

    it("TexturesAndBumpMapsAreSharedSceneResources", () => {
        // 1. Arrange
        const path = TEMP_DIR + "reader_mit_textures.ray";
        fs.writeFileSync(
            path,
            "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" +
                'texture "' +
                VITRAL_REPOSITORY_ROOT +
                '/etc/textures/miniearth.png"\n' +
                'bumpmap "' +
                VITRAL_REPOSITORY_ROOT +
                '/etc/bumpmaps/earth.bw" 1 1 0.2\n' +
                "sphere -2 0 0 1\nsphere 2 0 0 1\n" +
                'texture "' +
                VITRAL_REPOSITORY_ROOT +
                '/etc/textures/miniearth.png"\n' +
                "notexture\nnobumpmap\nsphere 0 0 2 1\n",
        );
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(path, scene);
        fs.rmSync(path);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        expectNe(null, bodies.get(0).getTexture());
        expectEq(bodies.get(0).getTexture(), bodies.get(1).getTexture());
        expectNe(null, bodies.get(0).getNormalMap());
        expectEq(bodies.get(0).getNormalMap(), bodies.get(1).getNormalMap());
        expectEq(null, bodies.get(2).getTexture());
        expectEq(null, bodies.get(2).getNormalMap());
        // A repeated texture file is loaded once.
        expectEq(1, scene.getImages().size());
        expectEq(1, scene.getNormalMaps().size());

        // Action
        // Removing a body leaves the shared resources to the scene.
        bodies.remove(0);

        // Assert
        expectEq(scene.getImages().get(0), bodies.get(0).getTexture());
    });

    it("ResourcesResolveFromTheSceneDirectory", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action
        // bumpMapping.ray names its files relative to its own directory.
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/bumpMapping.ray", scene);

        // Assert
        expectEq(1, scene.getSimpleBodies().size());
        expectNe(null, scene.getSimpleBodies().get(0).getTexture());
        expectNe(null, scene.getSimpleBodies().get(0).getNormalMap());
    });

    it("UnknownAndMalformedCommandsAreRejected", () => {
        // 1. Arrange
        const bodies = [
            "spheer 0 0 0 1\n",
            "cube 0 0 0 -1\n",
            "texture /nonexistent/file.png\n",
            "quads\nv 0 0 0\nq 0 1 2 3\nend\n",
            "rotation 1 2\n",
            "v 0 0 0\n",
            "light 1 1 1 spot 0 0 0\n",
            "appel 4 0 0 0\n",
            "quads\nv 0 0 0\n",
            "csg union\ntorus 0 0 0 1 0.2\nend\n",
        ];
        const path = TEMP_DIR + "reader_mit_commands_malformed.ray";

        // Action / Assert
        for (let i = 0; i < 10; ++i) {
            fs.writeFileSync(path, "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" + bodies[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Clean up
        fs.rmSync(path);
    });

    it("PrismsAreParametricBodiesAndCsgOperands", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // The star prism is hit on its top cap; its notch between two points is not
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/prism_csg.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        const star = bodies.get(1).getGeometry();
        expectEq(4, bodies.size());
        expectTrue(star instanceof Prism);
        expectEq(10, (star as Prism).getNumberOfSides());
        expectDoubleEq(0.6, (star as Prism).getHeight());
        expectDoubleEq(-2.3, bodies.get(1).getPosition().x());
        expectTrue(bodies.get(2) instanceof CsgBody);
        expectTrue(bodies.get(3) instanceof CsgBody);

        // Action
        const isFirstHit = bodies
            .get(1)
            .doIntersectionFirstHit(new Ray(new Vector3Dd(-2.3, 0, 5), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        expectTrue(isFirstHit);
        expectNear(5 - 0.6, hit.getHitDistance(), 1e-9);

        // Action
        const isSecondHit = bodies
            .get(1)
            .doIntersectionFirstHit(new Ray(new Vector3Dd(-2.3 - 0.411449, 0.566312, 5), new Vector3Dd(0, 0, -1)), hit);
        const isThirdHit = bodies
            .get(2)
            .doIntersectionFirstHit(new Ray(new Vector3Dd(0, 0, 5), new Vector3Dd(0, 0, -1)), hit);

        // Assert
        expectFalse(isSecondHit);
        // The spherical bite of the difference: the ray down the axis reaches the
        // bottom of the bite, at z = 1.4 - 0.75
        expectTrue(isThirdHit);
        expectNear(5 - 0.65, hit.getHitDistance(), 1e-9);
    });

    it("MalformedPrismsAreRejected", () => {
        // 1. Arrange
        const lines = [
            "prism 0 0 0 1 2 0 0 1 0\n",
            "prism 0 0 0 -1 3 0 0 1 0 0 1\n",
            "prism 0 0 0 1 3 0 0 1 0\n",
            "prism 0 0 0 1 4 0 0 1 1 1 0 0 1\n",
            "prism 0 0 0 1 3 0 0 1 0 0 1 7\n",
        ];
        const path = TEMP_DIR + "reader_mit_prism_malformed.ray";

        // Action / Assert
        for (let i = 0; i < 5; ++i) {
            fs.writeFileSync(path, "eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n" + lines[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Clean up
        fs.rmSync(path);
    });

    /**
Translation of `java/base/src/test/vsdk/toolkit/io/geometry/mit/ReaderMitSceneTest.java`.
`String.getBytes(UTF_8)` is `TextEncoder.encode`; AssertJ's `isNotSameAs` is
reference inequality.
*/

    function importScene(reader: ReaderMitScene, width: number, height: number): SimpleScene {
        const scene = new SimpleScene();
        const sceneDescription =
            "viewport " +
            width +
            " " +
            height +
            "\n" +
            "eye 0 0 10\n" +
            "lookat 0 0 0\n" +
            "up 0 1 0\n" +
            "fov 30\n" +
            "background 0 0 0\n" +
            "light 1 1 1 ambient\n" +
            "sphere 0 0 0 1\n";

        const is = new ByteArrayInputStream(new TextEncoder().encode(sceneDescription));
        try {
            reader.importEnvironment(is, scene);
        } finally {
            is.close();
        }
        return scene;
    }

    it("givenSameReader_whenImportingMultipleScenes_thenScenesKeepIndependentCameras", () => {
        // 1. Arrange
        const reader = new ReaderMitScene();

        // Action
        const firstScene = importScene(reader, 123, 45);
        const firstCamera = firstScene.getActiveCamera();

        const secondScene = importScene(reader, 640, 480);
        const secondCamera = secondScene.getActiveCamera();

        // Assert
        expect(firstCamera).not.toBe(secondCamera);
        expect(firstCamera.getViewportXSize()).toBe(123.0);
        expect(firstCamera.getViewportYSize()).toBe(45.0);
        expect(secondCamera.getViewportXSize()).toBe(640.0);
        expect(secondCamera.getViewportYSize()).toBe(480.0);
    });

    it("givenMitTriangleScene_whenImported_thenMeshesAreDoubleSidedForRasterRendering", () => {
        // 1. Arrange
        const sceneDescription = "triangles\n" + "v 0 0 0\n" + "v 1 0 0\n" + "v 0 1 0\n" + "f 0 1 2\n" + "end\n";
        const scene = new SimpleScene();

        const is = new ByteArrayInputStream(new TextEncoder().encode(sceneDescription));

        // Action
        try {
            new ReaderMitScene().importEnvironment(is, scene);
        } finally {
            is.close();
        }

        // Assert
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(mesh.isDoubleSided()).toBe(true);
    });

    it("CowImportsFacesMaterialsAndHasRealHits", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();
        const groundHit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        let found = false;

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/cow.ray", scene);
        const bodies = scene.getSimpleBodies();
        let total = 0;
        const groundGeometry = bodies.get(0).getGeometry();
        const ground = groundGeometry as TriangleMesh;
        const bounds = new GeometryBounds();
        ground.getBounds(bounds);

        // Assert
        expectEq(6, bodies.size());
        for (let i = 0; i < bodies.size(); ++i) {
            const mesh = bodies.get(i).getGeometry();
            expectTrue(mesh instanceof TriangleMesh);
            expectNe(null, bodies.get(i).getMaterial());
            expectGt((mesh as TriangleMesh).getNumTriangles(), 0);
            total += (mesh as TriangleMesh).getNumTriangles();
        }
        expectEq(3640, total);
        expectTrue(groundGeometry instanceof TriangleMesh);
        expectEq(2, ground.getNumTriangles());
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectDoubleEq(-10, bounds.getMinimum().x());
        expectDoubleEq(-4, bounds.getMinimum().y());
        expectDoubleEq(10, bounds.getMaximum().z());

        // Action
        const isHit = ground.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(0, 0, 0), new Vector3Dd(0, -1, 0)),
            groundHit,
        );

        // Assert
        const cowGeometry = bodies.get(1).getGeometry();
        const cow = cowGeometry as TriangleMesh;
        const indices = cow.getTriangleIndexes()!;
        const positions = cow.getVertexPositions()!;
        expectTrue(isHit);
        expectDoubleEq(-4, groundHit.getPoint().y());
        expectTrue(cowGeometry instanceof TriangleMesh);

        // Action / Assert
        for (let i = 0; i < cow.getNumTriangles() && !found; ++i) {
            const a = indices[i * 3]!;
            const b = indices[i * 3 + 1]!;
            const c = indices[i * 3 + 2]!;
            const p = new Vector3Dd(positions[a * 3]!, positions[a * 3 + 1]!, positions[a * 3 + 2]!);
            const q = new Vector3Dd(positions[b * 3]!, positions[b * 3 + 1]!, positions[b * 3 + 2]!);
            const r = new Vector3Dd(positions[c * 3]!, positions[c * 3 + 1]!, positions[c * 3 + 2]!);
            const cross = q.subtract(p).crossProduct(r.subtract(p));
            if (cross.dotProduct(cross) < 1e-8) continue;
            const normal = cross.normalized();
            const center = p
                .add(q)
                .add(r)
                .multiply(1.0 / 3.0);
            const sample = Ray.fromAffine(center.add(normal), normal.multiply(-1));
            const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            found = cow.doIntersectionFirstHit(sample, hit);
            if (found) {
                const typed = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
                const boundary = new RayBoundary();
                expectEq(
                    RayFirstHitStatus.Hit,
                    cow.queryFirstHit(sample, new RayCrossingQuery(0, 10), typed, boundary),
                );
                expectEq(cow, boundary.getGeometry());
                expectGe(boundary.getSurfaceIndex(), 0);
            }
        }

        // Assert
        expectTrue(found);
    });

    it("BoxAndHalfSpaceProduceActualSolidIntervals", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();
        const result = new RaySolidClassification();
        const boxRay = Ray.fromAffine(new Vector3Dd(-2, 0, 0.5), new Vector3Dd(1, 0, 0));
        const groundRay = Ray.fromAffine(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, -1));

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/box_offsets.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        expectTrue(bodies.get(0).getGeometry() instanceof PlanarHalfSpace);
        expectTrue(bodies.get(1).getGeometry() instanceof Box);

        // Action
        const boxRaySolidStatus = bodies.get(1).classifyRay(boxRay, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, boxRaySolidStatus);
        expectEq(2, result.getBoundaries().size());
        expectNear(0.8, result.getBoundaries().get(0).getT(), 1e-12);
        expectNear(2.1, result.getBoundaries().get(1).getT(), 1e-12);

        // Action
        const groundRaySolidStatus = bodies.get(0).classifyRay(groundRay, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, groundRaySolidStatus);
        expectEq(1, result.getBoundaries().size());
        expectEq(2, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0).getT());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
    });

    it("SculptureBlocksBuildCsgBodiesWithTheirEvaluator", () => {
        // 1. Arrange
        const files = [
            VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/csg_sculpture.ray",
            VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/csg_sculpture_pov.ray",
        ];

        // Action / Assert
        for (let i = 0; i < 2; ++i) {
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            reader.importEnvironment(files[i]!, scene);
            const bodies = scene.getSimpleBodies();
            expectEq(2, bodies.size());
            const body = bodies.get(1);
            expectTrue(body instanceof CsgBody);
            const csg = body as CsgBody;
            expectEq(i === 0 ? CsgBodyEvaluator.ROTH : CsgBodyEvaluator.CROSSING_MEMBERSHIP, csg.getEvaluator());
            expectEq(3, csg.getNodeCount());
            expectEq(5, csg.getLeafCount());
            expectNe(csg.getLeaf(0)!.getMaterial(), csg.getLeaf(2)!.getMaterial());
            const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
            // Down the vertical hole: Roth sees no solid; the POV heuristic keeps the
            // nested union's internal surface of the x-axis cylinder.
            const axisHit = csg.doIntersectionFirstHit(
                Ray.fromAffine(new Vector3Dd(0, 0, 3), new Vector3Dd(0, 0, -1)),
                hit,
            );
            expectEq(i === 1, axisHit);
            if (axisHit) expectNear(3 - (0.8 + Math.sqrt(0.24)), hit.getHitDistance(), 1e-12);
            hit.reset(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);
            expectTrue(
                csg.doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(0.6, 0, 3), new Vector3Dd(0, 0, -1)), hit),
            );
            expectNear(1.45, hit.getHitDistance(), 1e-12);
            expectNear(1, hit.getNormal().z(), 1e-12);
            expectEq(csg.getLeaf(0)!.getMaterial(), csg.getAppearance(hit.getMaterialIndex()).getMaterial());
        }
    });

    it("MalformedBlocksAreRejected", () => {
        // 1. Arrange
        const bodies = [
            "csg union\nsphere 0 0 0 1\n",
            "csg xor\nsphere 0 0 0 1\nend\n",
            "csg union roth\ncsg intersection pov\nend\nend\n",
            "csg union\ntriangles\nend\nend\n",
        ];
        const path = TEMP_DIR + "reader_mit_csg_malformed.ray";

        // Action / Assert
        for (let i = 0; i < 4; ++i) {
            fs.writeFileSync(path, bodies[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Clean up
        fs.rmSync(path);
    });

    it("PolySceneBuildsPlacedPolynomialBodies", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();
        // The tilted torus is hit on its outer equator from -x.
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/poly_surfaces.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        const torusGeometry = bodies.get(1).getGeometry();
        const torus = torusGeometry as PolynomialSurface;
        expectEq(3, bodies.size());
        expectTrue(torusGeometry instanceof PolynomialSurface);
        expectEq(4, torus.getOrder());
        expectTrue(torus.usesSturmSequences());
        expectDoubleEq(-3.2, torus.getCoefficients()[PolynomialSurface.getTermIndex(4, 2, 0, 0)]!);
        expectDoubleEq(-1.7, bodies.get(1).getAffinePlacement().get(0, 3));

        // Action
        const isFirstHit = bodies
            .get(1)
            .doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-6, 0, 0.5), new Vector3Dd(1, 0, 0)), hit);

        // Assert
        const saddleBody = bodies.get(2);
        const saddle = saddleBody as CsgBody;
        expectTrue(isFirstHit);
        expectNear(6 - 1.7 - 1.6, hit.getHitDistance(), 1e-9);
        expectNear(-1, hit.getNormal().x(), 1e-9);
        expectTrue(saddleBody instanceof CsgBody);
        expectEq(2, saddle.getLeafCount());
        expectTrue(saddle.getLeaf(0)!.getGeometry() instanceof PolynomialSurface);

        // Action
        // Below the saddle (z < 0 on its x = 0 line) the cut sphere is solid.
        hit.reset(RayHit.DETAIL_POINT);
        const isSaddleHit = saddle.doIntersectionFirstHit(
            Ray.fromAffine(new Vector3Dd(1.7, -5, -0.3), new Vector3Dd(0, 1, 0)),
            hit,
        );

        // Assert
        expectTrue(isSaddleHit);
        expectNear(5 - Math.sqrt(1.21 - 0.25), hit.getHitDistance(), 1e-9);
    });

    it("MalformedPolyAndTransformLinesAreRejected", () => {
        // 1. Arrange
        const bodies = [
            "poly 8\nend\n",
            "poly 3\nterm 1 2 2 0\nend\n",
            "poly 2\nterm 1 2 0 0\n",
            "poly 2 fast\nend\n",
            "poly 2\nsphere 0 0 0 1\nend\n",
            "transform 1 0 0 0 0 1 0 0 0 0 0 0\nsphere 0 0 0 1\n",
            "transform 1 0 0 0 0 1 0 0 0 0 1 0\n",
        ];
        const path = TEMP_DIR + "reader_mit_poly_malformed.ray";

        // Action / Assert
        for (let i = 0; i < 7; ++i) {
            fs.writeFileSync(path, bodies[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Clean up
        fs.rmSync(path);
    });

    it("PatchSceneBuildsDomeAndSheet", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();
        // Straight down onto the dome's pole at height 1.4.
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        let found = false;

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/bezier_patches.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        const quadrant = bodies.get(1).getGeometry();
        const sheet = bodies.get(5).getGeometry();
        expectEq(6, bodies.size());
        expectTrue(quadrant instanceof SubdividedBezierPatch);
        expectEq(BezierPatchSubdivision.PrecomputedGrid, (quadrant as SubdividedBezierPatch).getSubdivision());
        expectEq(10, (quadrant as SubdividedBezierPatch).getUSteps());
        expectTrue(sheet instanceof SubdividedBezierPatch);
        expectEq(BezierPatchSubdivision.AdaptiveTree, (sheet as SubdividedBezierPatch).getSubdivision());

        // Action
        for (let i = 1; i <= 4 && !found; ++i) {
            found = bodies
                .get(i)
                .doIntersectionFirstHit(Ray.fromAffine(new Vector3Dd(-1.52, 0.03, 5), new Vector3Dd(0, 0, -1)), hit);
        }

        // Assert
        expectTrue(found);
        expectNear(5 - 1.4, hit.getHitDistance(), 0.02);
        expectGt(hit.getNormal().z(), 0.9);
    });

    it("MalformedPatchBlocksAreRejected", () => {
        // 1. Arrange
        let controls = "";
        for (let i = 0; i < 16; ++i) controls += "control " + String(i % 4) + " " + String(Math.trunc(i / 4)) + " 0\n";
        const bodies = [
            "patch curved 4 4\n" + controls + "end\n",
            "patch grid 0 4\n" + controls + "end\n",
            "patch grid 4 4\ncontrol 0 0 0\nend\n",
            "patch grid 4 4\n" + controls + "control 0 0 0\nend\n",
            "patch tree 3 3 flatness\n" + controls + "end\n",
            "csg union\npatch grid 2 2\n" + controls + "end\nend\n",
        ];
        const camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
        const path = TEMP_DIR + "reader_mit_patch_malformed.ray";
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action / Assert
        for (let i = 0; i < 6; ++i) {
            fs.writeFileSync(path, camera + bodies[i]!);
            const scene = new SimpleScene();
            const reader = new ReaderMitScene();
            expectThrow(Exception, () => reader.importEnvironment(path, scene), String(i));
        }

        // Action
        fs.writeFileSync(path, camera + "patch tree 3 3 flatness 0.05\n" + controls + "end\n");
        reader.importEnvironment(path, scene);
        fs.rmSync(path);

        // Assert
        expectEq(1, scene.getSimpleBodies().size());
    });

    it("given_mitSurfaceWithIndex_when_reading_then_materialKeepsIt", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/glass_lens.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        expectDoubleEq(0.0, bodies.get(1).getMaterial()!.getRefractionCoefficient());
        expectDoubleEq(0.9, bodies.get(2).getMaterial()!.getRefractionCoefficient());
        expectDoubleEq(1.5, bodies.get(2).getMaterial()!.getIndexOfRefraction());
    });

    it("given_blobScene_when_reading_then_buildsItsBlobs", () => {
        // 1. Arrange
        const scene = new SimpleScene();
        const reader = new ReaderMitScene();

        // Action
        reader.importEnvironment(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/blob_molecule.ray", scene);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        expectTrue(bodies.get(1).getGeometry() instanceof BlobSolid);
        const atoms = bodies.get(1).getGeometry() as BlobSolid;
        expectDoubleEq(0.6, atoms.getThreshold());
        expectFalse(atoms.usesSturmSequences());
        expectEq(4, atoms.getComponentCount());
        expectDoubleEq(-0.6, atoms.getComponent(3).getStrength());
        expectDoubleEq(0.7, atoms.getComponent(3).getRadius());
        expectDoubleEq(-0.9, atoms.getComponent(3).getCenter().y());
        expectTrue(bodies.get(2) instanceof CsgBody);
        const cut = bodies.get(2) as CsgBody;
        expectEq(2, cut.getLeafCount());
        expectTrue(cut.getLeaf(0)!.getGeometry() instanceof BlobSolid);
        const chain = cut.getLeaf(0)!.getGeometry() as BlobSolid;
        expectDoubleEq(0.5, chain.getThreshold());
        expectTrue(chain.usesSturmSequences());
        expectEq(4, chain.getComponentCount());
        // The transform places the csg body
        expectDoubleEq(1.6, cut.getAffinePlacement().get(0, 3));
    });

    it("given_malformedBlobLines_when_reading_then_rejectsThem", () => {
        // 1. Arrange
        const scenes = [
            "blob\nend\n",
            "blob 0.5 fast\nend\n",
            "blob 0.5\ncomponent 1 1 0 0\nend\n",
            "blob 0.5\ncomponent 1 0 0 0 0\nend\n",
            "blob 0.5\nend\n",
            "blob 0.5\nsphere 0 0 0 1\nend\n",
            "blob 0.5\ncomponent 1 1 0 0 0\n",
        ];

        // Action / Assert
        expectRejected("reader_mit_blob_malformed.ray", scenes);
    });

    it("given_objCommand_when_reading_then_placesTheBodiesOfTheFile", () => {
        // 1. Arrange
        const model = TEMP_DIR + "reader_mit_obj_triangle.obj";
        fs.writeFileSync(model, "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");

        // Action
        const scene = readLines(
            "reader_mit_obj.ray",
            "rotation 0.3 0 0\nobj reader_mit_obj_triangle.obj 1 2 3 2\nrotation 0 0 0\n" +
                'obj "reader_mit_obj_triangle.obj" -1 0 0\n',
        );
        fs.rmSync(model);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(2, bodies.size());
        expectTrue(bodies.get(0).getGeometry() instanceof TriangleMeshGroup);
        expectNe(null, bodies.get(0).getMaterial());
        expectTrue(
            bodies
                .get(0)
                .getPosition()
                .equals(new Vector3Dd(1, 2, 3)),
        );
        expectTrue(
            bodies
                .get(0)
                .getScale()
                .equals(new Vector3Dd(2, 2, 2)),
        );
        const rotation = new Matrix4x4d().eulerAnglesRotation(0.3, 0, 0);
        const first: SimpleBody = bodies.get(0);
        for (let row = 0; row < 4; ++row) {
            for (let column = 0; column < 4; ++column) {
                expectNear(rotation.get(row, column), first.getRotation().get(row, column), 1e-12);
            }
        }
        expectTrue(
            bodies
                .get(1)
                .getPosition()
                .equals(new Vector3Dd(-1, 0, 0)),
        );
        expectTrue(
            bodies
                .get(1)
                .getScale()
                .equals(new Vector3Dd(1, 1, 1)),
        );
        expectDoubleEq(1.0, bodies.get(1).getRotation().get(0, 0));
    });

    it("given_malformedObjLines_when_reading_then_rejectsThem", () => {
        // 1. Arrange
        const model = TEMP_DIR + "reader_mit_obj_rejected.obj";
        fs.writeFileSync(model, "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
        const scenes = [
            "obj reader_mit_obj_rejected.obj 1 2\n",
            "obj reader_mit_obj_rejected.obj 1 2 3 0\n",
            "obj reader_mit_obj_missing.obj 0 0 0\n",
            "transform 1 0 0 0 0 1 0 0 0 0 1 0\nobj reader_mit_obj_rejected.obj 0 0 0\n",
            "csg union\nobj reader_mit_obj_rejected.obj 0 0 0\nend\n",
        ];

        // Action / Assert
        expectRejected("reader_mit_obj_malformed.ray", scenes);
        fs.rmSync(model);
    });

    it("given_polyhedralCommands_when_reading_then_buildsPlacedSolids", () => {
        // 1. Arrange
        const lines = "polybox 1 2 3 2 4 6\nappel 2 0 0 1 0.5\nappel 3 0 0 0\n";

        // Action
        const scene = readLines("reader_mit_polyhedral.ray", lines);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        expectTrue(bodies.get(0).getGeometry() instanceof PolyhedralBoundedSolid);
        const box = bodies.get(0).getGeometry()!.getMinMax();
        const expected = [-1, -2, -3, 1, 2, 3];
        for (let i = 0; i < 6; ++i) {
            expectNear(expected[i]!, box[i]!, 1e-12);
        }
        expectTrue(
            bodies
                .get(0)
                .getPosition()
                .equals(new Vector3Dd(1, 2, 3)),
        );
        // The APPEL objects are centered on the origin.
        const appel = bodies.get(1).getGeometry()!.getMinMax();
        expectNear(0, appel[0]! + appel[3]!, 1e-12);
        expectNear(0, appel[1]! + appel[4]!, 1e-12);
        expectNear(0, appel[2]! + appel[5]!, 1e-12);
        expectTrue(
            bodies
                .get(1)
                .getPosition()
                .equals(new Vector3Dd(0, 0, 1)),
        );
        expectTrue(
            bodies
                .get(1)
                .getScale()
                .equals(new Vector3Dd(0.5, 0.5, 0.5)),
        );
        expectTrue(
            bodies
                .get(2)
                .getScale()
                .equals(new Vector3Dd(1, 1, 1)),
        );
    });

    it("given_cubeCylinderAndSmoothPatch_when_reading_then_buildsTheirBodies", () => {
        // 1. Arrange
        let lines = "cube 1 2 3 2\ncylinder 0 0 1 1 0.5 2\npatch smooth 3 5\n";
        for (let i = 0; i < 16; ++i) lines += "control " + (i % 4) + " " + Math.trunc(i / 4) + " 0\n";
        lines += "end\n";

        // Action
        const scene = readLines("reader_mit_cube_cylinder.ray", lines);

        // Assert
        const bodies = scene.getSimpleBodies();
        expectEq(3, bodies.size());
        const cube = bodies.get(0).getGeometry() as Box;
        expectTrue(cube.getSize().equals(new Vector3Dd(2, 2, 2)));
        expectTrue(
            bodies
                .get(0)
                .getPosition()
                .equals(new Vector3Dd(1, 2, 3)),
        );
        const cylinder = bodies.get(1).getGeometry() as Cone;
        expectEq(1.0, cylinder.getBottomRadius());
        expectEq(0.5, cylinder.getTopRadius());
        expectEq(2.0, cylinder.getHeight());
        expectTrue(
            bodies
                .get(1)
                .getPosition()
                .equals(new Vector3Dd(0, 0, 1)),
        );
        const patch = bodies.get(2).getGeometry() as SubdividedBezierPatch;
        expectEq(BezierPatchSubdivision.SmoothGrid, patch.getSubdivision());
        expectEq(3, patch.getUSteps());
        expectEq(5, patch.getVSteps());
    });

    it("given_malformedPolyhedralLines_when_reading_then_rejectsThem", () => {
        // 1. Arrange
        const scenes = [
            "polybox 0 0 0 1 1 0\n",
            "polybox 0 0 0 1 1\n",
            "appel 1 0 0\n",
            "appel 2 0 0 0 -1\n",
            "appel 0 0 0 0\n",
            "csg union\npolybox 0 0 0 1 1 1\nend\n",
        ];

        // Action / Assert
        expectRejected("reader_mit_polyhedral_malformed.ray", scenes);
    });

    it("given_blocksWithCommandsOfOtherBlocks_when_reading_then_rejectsThem", () => {
        // 1. Arrange
        const scenes = [
            "triangles\nv 0 0 0\nq 1 2 3 4\nend\n",
            "quads\nv 0 0 0\nf 1 2 3\nend\n",
            "triangles\nquads\nend\nend\n",
            "csg union\ncylinder 0 0 0 1 1 1\nsphere 0 0 0 1\nend\n",
            "csg union\nquads\nend\nend\n",
            "transform 1 0 0 0 0 1 0 0 0 0 1 0\nquads\nend\n",
        ];

        // Action / Assert
        expectRejected("reader_mit_blocks_malformed.ray", scenes);
    });
});
