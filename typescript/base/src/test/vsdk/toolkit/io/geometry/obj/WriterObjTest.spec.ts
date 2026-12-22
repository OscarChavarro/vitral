// Port of java/base/src/test/vsdk/toolkit/io/geometry/obj/WriterObjTest.java.
// The file of the round trip is a text in memory, read back through an
// ObjResourceProvider over it (Java writes and reads a file).
import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { FileNotFoundException } from "java/io/FileNotFoundException.js";
import type { Reader } from "java/io/Reader.js";
import { StringReader } from "java/io/StringReader.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { FunctionalExplicitSurface } from "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import type { TriangleMeshGroup } from "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import type { ObjResourceProvider } from "vsdk/toolkit/io/geometry/obj/ObjResourceProvider.js";
import { ReaderObj } from "vsdk/toolkit/io/geometry/obj/ReaderObj.js";
import { WriterObj } from "vsdk/toolkit/io/geometry/obj/WriterObj.js";

/** A single OBJ text in memory. */
class Resource implements ObjResourceProvider {
    public constructor(private readonly text: string) {}

    public openReader(resourceName: string): Reader {
        if (resourceName !== "written.obj") {
            throw new FileNotFoundException(resourceName);
        }
        return new StringReader(this.text);
    }

    public resolveSibling(_resourceName: string, siblingName: string): string {
        return siblingName;
    }
}

/**
A triangle at the height z: (0, 0, z), (1, 0, z) and (0, 1, z), with the
texture coordinates (0, 0), (1, 0) and (0, 1) and the normal (0, 0, 1)
when asked for.
*/
function triangle(z: number, withUvs: boolean, withNormals: boolean): TriangleMesh {
    const mesh = new TriangleMesh();
    mesh.initVertexPositionsArray(3);
    const positions = mesh.getVertexPositions()!;
    positions[3] = 1;
    positions[7] = 1;
    positions[2] = positions[5] = positions[8] = z;
    if (withUvs) {
        mesh.initVertexUvsArray();
        mesh.getVertexUvs()![2] = 1;
        mesh.getVertexUvs()![5] = 1;
    }
    if (withNormals) {
        mesh.initVertexNormalsArray();
        const normals = mesh.getVertexNormals()!;
        normals[2] = normals[5] = normals[8] = 1;
    }
    mesh.initTriangleArrays(1);
    mesh.getTriangleIndexes()![1] = 1;
    mesh.getTriangleIndexes()![2] = 2;
    return mesh;
}

function scene(...geometries: Geometry[]): SimpleScene {
    const result = new SimpleScene();
    for (const geometry of geometries) {
        const body = new SimpleBody();
        body.setGeometry(geometry);
        result.getSimpleBodies().add(body);
    }
    return result;
}

function write(inScene: SimpleScene): string {
    const out = new ByteArrayOutputStream();
    WriterObj.exportEnvironment(out, inScene);
    return new TextDecoder().decode(out.toByteArray());
}

/** The position of a corner of the triangles of the mesh. */
function cornerPosition(mesh: TriangleMesh, corner: number): number[] {
    const vertex = mesh.getTriangleIndexes()![corner]!;
    const positions = mesh.getVertexPositions()!;
    return [positions[3 * vertex]!, positions[3 * vertex + 1]!, positions[3 * vertex + 2]!];
}

function faces(text: string): string[] {
    return text.split("\n").filter((line) => line.startsWith("f "));
}

describe("WriterObjTest", () => {
    it("given_meshWithUvsAndNormals_when_writing_then_writesItYUp", () => {
        // 1. Arrange
        const inScene = scene(triangle(2, true, true));

        // Action
        const text = write(inScene);

        // Assert
        expect(text).toBe(
            [
                "# OBJ File generated with VitralSDK.",
                "# http://sophia.javeriana.edu.co/~ochavarr",
                "# 3 vertex positions",
                "v 0.0 2.0 0.0",
                "v 1.0 2.0 0.0",
                "v 0.0 2.0 -1.0",
                "# 3 vertex texture coordinates",
                "vt 0.0 0.0",
                "vt 1.0 0.0",
                "vt 0.0 1.0",
                "# 3 vertex normals",
                "vn 0.0 1.0 0.0",
                "vn 0.0 1.0 0.0",
                "vn 0.0 1.0 0.0",
                "# 1 triangles",
                "o NewObject",
                "f 1/1/1 2/2/2 3/3/3",
                "",
            ].join("\n"),
        );
    });

    it("given_threeMeshes_when_writing_then_numbersTheVerticesOfEachAfterTheOthers", () => {
        // 1. Arrange
        const inScene = scene(triangle(0, false, false), triangle(1, false, false), triangle(2, false, false));

        // Action
        const text = write(inScene);

        // Assert
        expect(faces(text)).toEqual(["f 1 2 3", "f 4 5 6", "f 7 8 9"]);
    });

    it("given_meshesWithOnlyUvsOrOnlyNormals_when_writing_then_cornersReferToWhatTheyHave", () => {
        // 1. Arrange
        const inScene = scene(triangle(0, true, false), triangle(1, false, true));

        // Action
        const text = write(inScene);

        // Assert
        expect(faces(text)).toEqual(["f 1/1 2/2 3/3", "f 4//4 5//5 6//6"]);
    });

    it("given_sceneOfSeveralGeometries_when_readingTheFileBack_then_hasItsMeshes", () => {
        // 1. Arrange
        const mesh = triangle(2, true, true);
        const surface = new FunctionalExplicitSurface("x*y");
        const text = write(scene(mesh, new Sphere(1), surface));
        const back = new SimpleScene();

        // Action
        ReaderObj.importEnvironment("written.obj", back, new Resource(text));

        // Assert
        expect(back.getSimpleBodies().size()).toBe(1);
        const meshes = (back.getSimpleBodies().get(0).getGeometry() as TriangleMeshGroup).getMeshes();
        const originals = [mesh, surface.getInternalTriangleMesh()!];
        expect(meshes).toHaveLength(2);
        for (let i = 0; i < 2; i++) {
            expect(meshes[i]!.getNumTriangles()).toBe(originals[i]!.getNumTriangles());
            for (let corner = 0; corner < 3 * originals[i]!.getNumTriangles(); corner++) {
                const expected = cornerPosition(originals[i]!, corner);
                const read = cornerPosition(meshes[i]!, corner);
                for (let k = 0; k < 3; k++) {
                    expect(Math.abs(read[k]! - expected[k]!), `mesh ${i}, corner ${corner}`).toBeLessThanOrEqual(1e-12);
                }
            }
        }
    });
});
