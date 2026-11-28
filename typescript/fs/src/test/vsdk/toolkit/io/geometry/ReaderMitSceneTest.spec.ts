import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { ReaderMitScene } from "../../../../../main/vsdk/toolkit/io/geometry/ReaderMitScene.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/io/geometry/ReaderMitSceneTest.java`.
`String.getBytes(UTF_8)` is `TextEncoder.encode`; AssertJ's `isNotSameAs` is
reference inequality.
*/
describe("ReaderMitSceneTest", () => {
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
        // Arrange
        const reader = new ReaderMitScene();

        const firstScene = importScene(reader, 123, 45);
        const firstCamera = firstScene.getActiveCamera();

        const secondScene = importScene(reader, 640, 480);
        const secondCamera = secondScene.getActiveCamera();

        // Action

        // Assert
        expect(firstCamera).not.toBe(secondCamera);
        expect(firstCamera.getViewportXSize()).toBe(123.0);
        expect(firstCamera.getViewportYSize()).toBe(45.0);
        expect(secondCamera.getViewportXSize()).toBe(640.0);
        expect(secondCamera.getViewportYSize()).toBe(480.0);
    });

    it("givenMitTriangleScene_whenImported_thenMeshesAreDoubleSidedForRasterRendering", () => {
        const sceneDescription = "triangles\n" + "v 0 0 0\n" + "v 1 0 0\n" + "v 0 1 0\n" + "f 0 1 2\n" + "end\n";
        const scene = new SimpleScene();

        const is = new ByteArrayInputStream(new TextEncoder().encode(sceneDescription));
        try {
            new ReaderMitScene().importEnvironment(is, scene);
        } finally {
            is.close();
        }

        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(mesh.isDoubleSided()).toBe(true);
    });
});
