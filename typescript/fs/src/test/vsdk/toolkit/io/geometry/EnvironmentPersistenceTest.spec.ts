// Port of java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java
import * as fs from "node:fs";
import * as zlib from "node:zlib";
import { describe, expect, it } from "vitest";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { File } from "../../../../../main/java/io/File.js";
import { EnvironmentPersistence } from "../../../../../main/vsdk/toolkit/io/geometry/EnvironmentPersistence.js";
import { TEMP_DIR, VITRAL_REPOSITORY_ROOT } from "../../ReaderTestPaths.js";

/**
The scenes are read by the reader of the extension of their file, in upper or
lower case. The readers themselves are tested on their own. PLY files are read
by `importEnvironmentAsync`, which waits for the mesh workers.
*/
const FS_DIST: URL = new URL("../../../../../../dist/", import.meta.url);

describe("EnvironmentPersistenceTest", () => {
    const ASE_TRIANGLE =
        "*3DSMAX_ASCIIEXPORT\t200\n" +
        "*GEOMOBJECT {\n" +
        '\t*NODE_NAME "Tri01"\n' +
        "\t*MESH {\n" +
        "\t\t*MESH_VERTEX_LIST {\n" +
        "\t\t\t*MESH_VERTEX 0\t0 0 0\n" +
        "\t\t\t*MESH_VERTEX 1\t1 0 0\n" +
        "\t\t\t*MESH_VERTEX 2\t0 1 0\n" +
        "\t\t}\n" +
        "\t\t*MESH_FACE_LIST {\n" +
        "\t\t\t*MESH_FACE 0: A: 0 B: 1 C: 2 AB: 1 BC: 1 CA: 1\n" +
        "\t\t}\n" +
        "\t}\n" +
        "}\n";

    const VRML_TRIANGLE =
        "#VRML V2.0 utf8\n" +
        "Shape { geometry IndexedFaceSet {\n" +
        "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n" +
        "  coordIndex [ 0 1 2 -1 ]\n" +
        "} }\n";

    function path(name: string): string {
        return TEMP_DIR + "environment_" + process.pid + "_" + name;
    }

    function importFile(file: string): SimpleScene {
        const scene = new SimpleScene();
        try {
            EnvironmentPersistence.importEnvironment(new File(file), scene);
        } finally {
            fs.rmSync(file, { force: true });
        }
        return scene;
    }

    function trianglesOf(scene: SimpleScene): number {
        const geometry = scene.getSimpleBodies().get(0).getGeometry();
        if (geometry instanceof TriangleMeshGroup) {
            return geometry.getMeshAt(0).getNumTriangles();
        }
        return (geometry as TriangleMesh).getNumTriangles();
    }

    it("given_plyFile_when_importing_then_readsItsMesh", async () => {
        // 1. Arrange
        // The mesh workers run the compiled module, so the dispatcher is the compiled one
        const built = (await import(new URL("vsdk/toolkit/io/geometry/EnvironmentPersistence.js", FS_DIST).href)) as {
            EnvironmentPersistence: typeof EnvironmentPersistence;
        };
        const file = new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/mug.ply");
        const scene = new SimpleScene();

        // Action
        await built.EnvironmentPersistence.importEnvironmentAsync(file, scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        expect(trianglesOf(scene)).toBe(3450);
    });

    it("given_aseAndVrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension", () => {
        // 1. Arrange
        const names = ["triangle.ase", "triangle.ASE", "triangle.wrl", "triangle.WRL"];
        const texts = [ASE_TRIANGLE, ASE_TRIANGLE, VRML_TRIANGLE, VRML_TRIANGLE];

        for (let i = 0; i < names.length; i++) {
            const file = path(names[i]!);
            fs.writeFileSync(file, texts[i]!);

            // Action
            const scene = importFile(file);

            // Assert
            expect(scene.getSimpleBodies().size(), names[i]).toBe(1);
            expect(trianglesOf(scene), names[i]).toBe(1);
        }
    });

    it("given_gzipFile_when_importing_then_readsItAsVrml", () => {
        // 1. Arrange
        const file = path("triangle.wrl.gz");
        fs.writeFileSync(file, zlib.gzipSync(Buffer.from(VRML_TRIANGLE, "utf8")));

        // Action
        const scene = importFile(file);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        expect(trianglesOf(scene)).toBe(1);
    });

    it("given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty", () => {
        // 1. Arrange
        const file = path("triangle.txt");
        fs.writeFileSync(file, VRML_TRIANGLE);

        // Action
        const scene = importFile(file);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(0);
    });
});
