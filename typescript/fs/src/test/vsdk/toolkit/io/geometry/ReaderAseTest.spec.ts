// Port of java/base/src/test/vsdk/toolkit/io/geometry/ReaderAseTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import type { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { File } from "../../../../../main/java/io/File.js";
import { ReaderAse } from "../../../../../main/vsdk/toolkit/io/geometry/ReaderAse.js";
import { TEMP_DIR } from "../../ReaderTestPaths.js";

const HEADER =
    "*3DSMAX_ASCIIEXPORT\t200\n" +
    '*COMMENT "AsciiExport Version  2,00 - Mon Jan 01 00:00:00 2007"\n' +
    "*SCENE {\n" +
    '\t*SCENE_FILENAME "box.max"\n' +
    "\t*SCENE_BACKGROUND_STATIC 0.0000\t0.0000\t0.0000\n" +
    "}\n" +
    "*MATERIAL_LIST {\n" +
    "\t*MATERIAL 0 {\n" +
    '\t\t*MATERIAL_NAME "red"\n' +
    "\t}\n" +
    "}\n";

function face(n: number, a: number, b: number, c: number, tail: string): string {
    return "\t\t\t*MESH_FACE " + n + ": A: " + a + " B: " + b + " C: " + c + " AB: 1 BC: 1 CA: 1\t" + tail + "\n";
}

function vertex(n: number, coordinates: string): string {
    return "\t\t\t*MESH_VERTEX " + n + "\t" + coordinates + "\n";
}

/** A geometric object with the vertices and faces given. */
function object(name: string, vertices: string, faces: string): string {
    return (
        "*GEOMOBJECT {\n" +
        '\t*NODE_NAME "' +
        name +
        '"\n' +
        "\t*NODE_TM {\n" +
        '\t\t*NODE_NAME "' +
        name +
        '"\n' +
        "\t\t*TM_ROW0 1.0000\t0.0000\t0.0000\n" +
        "\t}\n" +
        "\t*MESH {\n" +
        "\t\t*TIMEVALUE 0\n" +
        "\t\t*MESH_NUMVERTEX 0\n" +
        "\t\t*MESH_VERTEX_LIST {\n" +
        vertices +
        "\t\t}\n" +
        "\t\t*MESH_FACE_LIST {\n" +
        faces +
        "\t\t}\n" +
        "\t\t*MESH_NORMALS {\n" +
        "\t\t\t*MESH_FACENORMAL 0\t0.0\t0.0\t1.0\n" +
        "\t\t}\n" +
        "\t}\n" +
        "\t*WIREFRAME_COLOR 0.1000\t0.2000\t0.3000\n" +
        "}\n"
    );
}

const SQUARE_VERTICES =
    vertex(0, "0.0\t0.0\t0.0") +
    vertex(1, "100.0\t0.0\t0.0") +
    vertex(2, "100.0\t100.0\t0.0") +
    vertex(3, "0.0\t100.0\t0.0") +
    vertex(4, "0.0\t0.0\t1.0e2") +
    '\t\t\t*COMMENT "not a vertex"\n';

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

function importText(text: string): SimpleScene {
    const path = TEMP_DIR + "reader_ase_" + process.pid + ".ase";
    const scene = new SimpleScene();

    fs.writeFileSync(path, text);
    try {
        ReaderAse.importEnvironment(new File(path), scene);
    } finally {
        fs.rmSync(path, { force: true });
    }
    return scene;
}

function meshesOf(scene: SimpleScene, body: number): TriangleMeshGroup {
    return scene.getSimpleBodies().get(body).getGeometry() as TriangleMeshGroup;
}

describe("ReaderAseTest", () => {
    it("given_objectsAndGroups_when_importing_then_addsABodyPerMesh", () => {
        // 1. Arrange
        const text =
            HEADER +
            object(
                "Box01",
                SQUARE_VERTICES,
                face(0, 0, 1, 2, "*MESH_SMOOTHING 2 \t*MESH_MTLID 1") +
                    face(1, 0, 2, 3, "*MESH_SMOOTHING 1,2 \t*MESH_MTLID 0") +
                    face(2, 0, 1, 4, "*MESH_SMOOTHING 1 \t*MESH_MTLID 0") +
                    '\t\t\t*COMMENT "not a face"\n',
            ) +
            '*GROUP "pair" {\n' +
            object(
                "Tri01",
                vertex(0, "0 0 0") + vertex(1, "200 0 0") + vertex(2, "0 200 0"),
                face(0, 0, 1, 2, "*MESH_SMOOTHING 3"),
            ) +
            '\t*HELPEROBJECT {\n\t\t*NODE_NAME "Dummy01"\n\t}\n' +
            "}\n" +
            '*LIGHTOBJECT {\n\t*NODE_NAME "Omni01"\n}\n' +
            '*GEOMOBJECT {\n\t*NODE_NAME "NoMesh"\n}\n';

        // Action
        const scene = importText(text);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(2);
        expect(scene.getSimpleBodies().get(0).getName()).toBe("Box01");
        expect(scene.getSimpleBodies().get(1).getName()).toBe("Tri01");

        const box = meshesOf(scene, 0);
        expect(box.getMeshes()).toHaveLength(2);
        const groupOne = box.getMeshes()[0]!;
        expect(Array.from(groupOne.getVertexPositions()!)).toEqual([0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1]);
        expect(Array.from(groupOne.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 3, 4]);
        const groupTwo = box.getMeshes()[1]!;
        expect(Array.from(groupTwo.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 3, 1]);

        const triangle = meshesOf(scene, 1).getMeshes()[0]!;
        expect(Array.from(triangle.getVertexPositions()!)).toEqual([0, 0, 0, 2, 0, 0, 0, 2, 0]);
    });

    it("given_facesWithoutSmoothingGroup_when_importing_then_keepsThemInOneMesh", () => {
        // 1. Arrange
        const text = object(
            "Square",
            SQUARE_VERTICES,
            face(0, 0, 1, 2, "*MESH_SMOOTHING \t*MESH_MTLID 0") +
                face(1, 0, 2, 3, "") +
                face(2, 0, 3, 4, "*MESH_SMOOTHING 1"),
        );

        // Action
        const scene = importText(text);

        // Assert
        const meshes = meshesOf(scene, 0);
        expect(meshes.getMeshes()).toHaveLength(2);
        expect(meshes.getMeshes()[0]!.getNumTriangles()).toBe(2);
        expect(meshes.getMeshes()[1]!.getNumTriangles()).toBe(1);
    });

    it("given_faceOfAMissingVertex_when_importing_then_leavesItOut", () => {
        // 1. Arrange
        const text = object(
            "Square",
            SQUARE_VERTICES,
            face(0, 0, 1, 9, "*MESH_SMOOTHING 1") + face(1, 0, 2, 3, "*MESH_SMOOTHING 1"),
        );

        // Action
        const scene = importText(text);

        // Assert
        const mesh = meshesOf(scene, 0).getMeshes()[0]!;
        expect(mesh.getNumTriangles()).toBe(1);
        expect(mesh.getNumVertices()).toBe(3);
    });

    it("given_verticesOutOfOrder_when_importing_then_throwsWithTheLine", () => {
        // 1. Arrange
        const text = object("Bad", vertex(0, "0 0 0") + vertex(2, "1 0 0"), "");

        // Action
        const error = thrown(() => importText(text));

        // Assert
        expect(error).toBeInstanceOf(IOException);
        expect(error.message).toContain("line 12");
        expect(error.message).toContain("vertex 1 is expected");
    });

    it("given_malformedLines_when_importing_then_throws", () => {
        // 1. Arrange
        const texts = [
            object("Bad", vertex(0, "0 x 0"), ""),
            object("Bad", vertex(0, "0 0"), ""),
            object("Bad", SQUARE_VERTICES, "\t\t\t*MESH_FACE 0: A: 0 B: 1\n"),
            object("Bad", SQUARE_VERTICES, face(0, 0, 1, 2, "*MESH_SMOOTHING 1,x")),
            object("Bad", SQUARE_VERTICES, face(0, 0, 1, 2, "*MESH_SMOOTHING 1 *MESH_MTLID one")),
            "*GEOMOBJECT {\n\t*NODE_NAME\n}\n",
        ];
        const problems = [
            "where a number is expected",
            "misses value 4",
            "misses the vertex C:",
            'smoothing groups "1,x"',
            "where an integer is expected",
            "misses value 1",
        ];

        texts.forEach((text, i) => {
            // Action
            const error = thrown(() => importText(text));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            expect(error.message, "case " + i).toContain(problems[i]!);
        });
    });

    it("given_unclosedBlocksAndQuotes_when_importing_then_readsToTheEnd", () => {
        // 1. Arrange
        const text =
            '*COMMENT "open quote\n\n' +
            '*GEOMOBJECT {\n\t*NODE_NAME "Open\n\t*MESH {\n' +
            "\t\t*MESH_VERTEX_LIST {\n" +
            vertex(0, "0 0 0") +
            vertex(1, "100 0 0") +
            vertex(2, "0 100 0") +
            "\t\t}\n\t\t*MESH_FACE_LIST {\n" +
            face(0, 0, 1, 2, "");

        // Action
        const scene = importText(text);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        expect(scene.getSimpleBodies().get(0).getName()).toBe("Open");
        expect(meshesOf(scene, 0).getMeshes()[0]!.getNumTriangles()).toBe(1);
    });
});
