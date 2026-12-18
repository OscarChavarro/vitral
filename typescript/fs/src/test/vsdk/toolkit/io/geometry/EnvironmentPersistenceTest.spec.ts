// Port of java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java
import * as fs from "node:fs";
import * as zlib from "node:zlib";
import { describe, expect, it } from "vitest";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { Sphere } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Sphere";
import { CubemapBackground } from "@vitral/base/vsdk/toolkit/environment/background/CubemapBackground";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { IOException } from "@vitral/base/java/io/IOException";
import { ImagePersistence } from "../../../../../main/vsdk/toolkit/io/image/ImagePersistence.js";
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

    /**
    Whether this build decodes the image (C++ port note: there VITRAL_WITH_PNG
    and VITRAL_WITH_JPEG tell; in Java, the PNG and JPEG readers are in the awt
    module, found only when it is on the class path)
    */
    function decodes(file: string): boolean {
        try {
            return ImagePersistence.importRGBA(new File(file)) !== null;
        } catch {
            return false;
        }
    }

    /** A JPEG image of the folder, for `decodes`; the folder itself when it has none */
    function firstJpegOf(folder: string): string {
        const names = fs.existsSync(folder) ? fs.readdirSync(folder) : [];
        for (const name of names) {
            if (name.toLowerCase().endsWith(".jpg")) {
                return folder + "/" + name;
            }
        }
        return folder;
    }

    /** The message of the IOException the import throws; empty when it throws none */
    function importProblem(file: string, scene: SimpleScene, messages: ArrayList<string> | null): string {
        try {
            EnvironmentPersistence.importEnvironment(new File(file), scene, messages);
        } catch (caught) {
            if (!(caught instanceof IOException)) {
                throw caught;
            }
            return caught.getMessage() ?? "";
        }
        return "";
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

    it("given_vrmlFileWithAnImageTexture_when_importing_then_readsTheImageBesideIt", () => {
        // 1. Arrange: etc/geometry/vrml/earth.wrl names ../../textures/miniearth.png
        const file = new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl");
        const scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        expect(scene.getSimpleBodies().get(0).getGeometry()).toBeInstanceOf(Sphere);
        if (decodes(VITRAL_REPOSITORY_ROOT + "/etc/textures/miniearth.png")) {
            const texture = scene.getSimpleBodies().get(0).getTexture();
            expect(texture).not.toBeNull();
            expect(texture!.getXSize()).toBeGreaterThan(0);
            expect(texture!.getYSize()).toBeGreaterThan(0);
        }
    });

    it("given_vrmlFileWithAPanorama_when_importing_then_makesACubemapOfTheJpegImages", (context) => {
        // 1. Arrange: etc/geometry/vrml/lightsAndBackground.wrl names the six faces of ../../cubemaps/dorise1
        if (!decodes(firstJpegOf(VITRAL_REPOSITORY_ROOT + "/etc/cubemaps/dorise1"))) {
            context.skip();
        }
        const file = new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/lightsAndBackground.wrl");
        const scene = new SimpleScene();

        // Action
        EnvironmentPersistence.importEnvironment(file, scene);

        // Assert
        expect(scene.getActiveBackground()).toBeInstanceOf(CubemapBackground);
        const cubemap = scene.getActiveBackground() as CubemapBackground;
        for (let i = 0; i < 6; i++) {
            expect(cubemap.getImages()[i]).not.toBeNull();
            expect(cubemap.getImages()[i]!.getXSize()).toBeGreaterThan(0);
        }
    });

    it("given_vrmlFileWithAnError_when_importing_then_throwsWithItsLineAndLeavesTheSceneAsItWas", () => {
        // 1. Arrange: a scene with one body; errors/unknownNode.wrl has an error on line 3
        const scene = new SimpleScene();
        EnvironmentPersistence.importEnvironment(
            new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earthPixel.wrl"),
            scene,
        );
        expect(scene.getSimpleBodies().size()).toBe(1);
        const messages = new ArrayList<string>();

        // Action
        const problem = importProblem(
            VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/errors/unknownNode.wrl",
            scene,
            messages,
        );

        // Assert
        expect(problem).toContain("line 3: error: unknown node type Teapot");
        expect(scene.getSimpleBodies().size()).toBe(1);
    });

    it("given_vrmlFileWithWarnings_when_importingWithMessages_then_givesThemWithTheirLines", () => {
        // 1. Arrange: grouping.wrl inlines doesNotExist.wrl on line 80
        const scene = new SimpleScene();
        const messages = new ArrayList<string>();

        // Action
        EnvironmentPersistence.importEnvironment(
            new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/grouping.wrl"),
            scene,
            messages,
        );

        // Assert
        expect(messages.size()).toBeGreaterThan(0);
        let missingInline = false;
        for (let i = 0; i < messages.size(); i++) {
            expect(messages.get(i).startsWith("grouping.wrl: line ")).toBe(true);
            missingInline = missingInline || messages.get(i).includes("line 80: warning:");
        }
        expect(missingInline).toBe(true);
        expect(scene.getSimpleBodies().size()).toBeGreaterThan(0);
    });

    it("given_gzipCompressedVrmlFile_when_importing_then_readsTheSameSceneAsThePlainOne", () => {
        // 1. Arrange
        const plain = new SimpleScene();
        const compressed = new SimpleScene();
        const plainMessages = new ArrayList<string>();
        const compressedMessages = new ArrayList<string>();

        // Action
        EnvironmentPersistence.importEnvironment(
            new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl"),
            plain,
            plainMessages,
        );
        EnvironmentPersistence.importEnvironment(
            new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl.gz"),
            compressed,
            compressedMessages,
        );

        // Assert
        expect(compressed.getSimpleBodies().size()).toBe(1);
        expect(compressed.getSimpleBodies().get(0).getGeometry()).toBeInstanceOf(Sphere);
        const sphere = compressed.getSimpleBodies().get(0).getGeometry() as Sphere;
        expect(sphere.getRadius()).toBe(6.371);
        expect(compressed.getCameras().size()).toBe(plain.getCameras().size());
        expect(compressed.getLights().size()).toBe(plain.getLights().size());
        expect(compressedMessages.size()).toBe(plainMessages.size());
        if (decodes(VITRAL_REPOSITORY_ROOT + "/etc/textures/miniearth.png")) {
            expect(compressed.getSimpleBodies().get(0).getTexture()).not.toBeNull();
        }
    });

    it("given_truncatedGzipVrmlFile_when_importing_then_throwsAndLeavesTheSceneAsItWas", () => {
        // 1. Arrange: the first half of earth.wrl.gz
        const bytes = fs.readFileSync(VITRAL_REPOSITORY_ROOT + "/etc/geometry/vrml/earth.wrl.gz");
        const file = path("truncated.wrl.gz");
        fs.writeFileSync(file, bytes.subarray(0, Math.trunc(bytes.length / 2)));
        const scene = new SimpleScene();

        // Action
        let problem: string;
        try {
            problem = importProblem(file, scene, null);
        } finally {
            fs.rmSync(file, { force: true });
        }

        // Assert
        expect(problem).toContain("gzip");
        expect(scene.getSimpleBodies().size()).toBe(0);
    });
});
