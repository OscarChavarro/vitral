// Port of the sample file test of
// java/base/src/test/vsdk/toolkit/io/geometry/obj/ReaderObjTest.java.
import { describe, expect, it } from "vitest";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import type { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { File } from "../../../../../../main/java/io/File.js";
import { ReaderObj } from "../../../../../../main/vsdk/toolkit/io/geometry/obj/ReaderObj.js";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

describe("ReaderObjTest", () => {
    it("given_sampleFile_when_reading_then_hasAMeshForEachGroup", () => {
        // 1. Arrange
        const file = new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/trivial.obj");
        const scene = new SimpleScene();

        // Action
        ReaderObj.importEnvironment(file, scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const body = scene.getSimpleBodies().get(0);
        expect(
            body
                .getMaterial()!
                .getDiffuse()
                .equals(new ColorRgb(0.5, 0.9, 0.5)),
        ).toBe(true);
        const meshes = (body.getGeometry() as TriangleMeshGroup).getMeshes();
        expect(meshes.map((mesh) => mesh.getName())).toEqual(["group1", "group2"]);
        const first = meshes[0]!;
        expect(first.getNumTriangles()).toBe(3);
        expect(first.getMaterials()!.map((material) => material.getName())).toEqual([
            "testRed",
            "testGreen",
            "testBlue",
        ]);
        expect(first.getMaterialRanges()).toEqual([
            [0, 0],
            [1, 0],
            [2, 1],
            [3, 2],
        ]);
        expect(meshes[1]!.getNumTriangles()).toBe(5);
        // Which textures are read depends on the image formats of the port
        const textureRanges = meshes[1]!.getTextureRanges();
        expect(textureRanges).toHaveLength(4);
        expect(textureRanges.map((range) => range[0])).toEqual([0, 0, 0, 0]);
    });
});
