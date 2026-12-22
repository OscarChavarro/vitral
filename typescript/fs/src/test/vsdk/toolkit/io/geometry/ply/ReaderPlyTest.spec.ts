// Port of the sample file test of
// java/base/src/test/vsdk/toolkit/io/geometry/ply/ReaderPlyTest.java. The file is
// read by the base reader, with the mesh workers in the test thread, since
// the worker module of the fs reader exists only once it is compiled.
import { describe, expect, it } from "vitest";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { ReaderPly } from "@vitral/base/vsdk/toolkit/io/geometry/ply/ReaderPly";
import {
    assembleReaderPlyMeshPart,
    type ReaderPlyWorkerFactory,
} from "@vitral/base/vsdk/toolkit/io/geometry/ply/ReaderPlyMeshWorker";
import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import { FileInputStream } from "../../../../../../main/java/io/FileInputStream.js";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

const inThread: ReaderPlyWorkerFactory = () => ({
    async execute(request) {
        return assembleReaderPlyMeshPart(request);
    },
    terminate() {},
});

describe("ReaderPlyTest", () => {
    it("given_sampleFile_when_importingTheEnvironment_then_addsItsMesh", async () => {
        // 1. Arrange
        const input = new BufferedInputStream(new FileInputStream(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mug.ply"));
        const scene = new SimpleScene();

        // Action
        try {
            await ReaderPly.importEnvironment(input, scene, inThread);
        } finally {
            input.close();
        }

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(mesh).toBeInstanceOf(TriangleMesh);
        expect(mesh.getNumVertices()).toBe(1725);
        expect(mesh.getNumTriangles()).toBe(3450);
        expect(scene.getSimpleBodies().get(0).getMaterial()!.isDoubleSided()).toBe(false);
    });
});
