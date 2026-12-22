// Port of java/base/src/test/vsdk/toolkit/io/geometry/obj/ReaderObjTest.java.
// The TypeScript reader opens its resources through an ObjResourceProvider,
// here one over texts in memory. The test of the sample file is in the fs
// package. The test of the textures is not ported: TypeScript has no
// ImagePersistence.importRGBA yet, so no texture can be read.
import { describe, expect, it } from "vitest";
import { FileNotFoundException } from "java/io/FileNotFoundException.js";
import { IOException } from "java/io/IOException.js";
import type { Reader } from "java/io/Reader.js";
import { StringReader } from "java/io/StringReader.js";
import type { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";
import type { TriangleMeshGroup } from "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.js";
import type { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import type { ObjResourceProvider } from "vsdk/toolkit/io/geometry/obj/ObjResourceProvider.js";
import { ReaderObj } from "vsdk/toolkit/io/geometry/obj/ReaderObj.js";

/** Resources in memory, in the folder "objects". */
class Resources implements ObjResourceProvider {
    private readonly texts = new Map<string, string>();

    public write(name: string, ...lines: string[]): string {
        this.texts.set("objects/" + name, lines.join("\n") + "\n");
        return "objects/" + name;
    }

    public openReader(resourceName: string): Reader {
        const text = this.texts.get(resourceName);
        if (text === undefined) {
            throw new FileNotFoundException(resourceName);
        }
        return new StringReader(text);
    }

    public resolveSibling(resourceName: string, siblingName: string): string {
        return resourceName.substring(0, resourceName.lastIndexOf("/") + 1) + siblingName;
    }
}

function read(resources: Resources, name: string): SimpleBody {
    const scene = new SimpleScene();
    ReaderObj.importEnvironment(name, scene, resources);
    expect(scene.getSimpleBodies().size()).toBe(1);
    return scene.getSimpleBodies().get(0);
}

function meshes(resources: Resources, name: string): TriangleMesh[] {
    return (read(resources, name).getGeometry() as TriangleMeshGroup).getMeshes();
}

/** The corner of a triangle as the file has it: (x, -z, y) is (x, y, z). */
function position(mesh: TriangleMesh, triangle: number, corner: number): number[] {
    const vertex = mesh.getTriangleIndexes()![3 * triangle + corner]!;
    const p = mesh.getVertexPositions()!;
    return [p[3 * vertex]!, p[3 * vertex + 2]!, -p[3 * vertex + 1]!];
}

function uv(mesh: TriangleMesh, triangle: number, corner: number): number[] {
    const vertex = mesh.getTriangleIndexes()![3 * triangle + corner]!;
    return [mesh.getVertexUvs()![2 * vertex]!, mesh.getVertexUvs()![2 * vertex + 1]!];
}

function normal(mesh: TriangleMesh, triangle: number, corner: number): number[] {
    const vertex = mesh.getTriangleIndexes()![3 * triangle + corner]!;
    const n = mesh.getVertexNormals()!;
    return [n[3 * vertex]!, n[3 * vertex + 2]!, -n[3 * vertex + 1]!];
}

function expectClose(actual: number[], expected: number[]): void {
    expect(actual).toHaveLength(expected.length);
    actual.forEach((value, i) => expect(value).toBeCloseTo(expected[i]!, 12));
}

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

describe("ReaderObjTest", () => {
    it("given_eachFormOfCorner_when_reading_then_findsItsIndexes", () => {
        // 1. Arrange
        const resources = new Resources();
        const file = resources.write(
            "corners.obj",
            "v 0 0 0",
            "v 1 0 0",
            "v 1 1 0",
            "v\t0 1 0",
            "vt 0.25 0.5 w",
            "vt 0.75 1 9",
            "vn 0 0 1",
            "vn 0 1 0",
            "f 1 2 3",
            "f -4 -2 -1",
            "f 1/1 2/2 3/1",
            "f 1//2 3//1 4//2",
            "f 2/2/1 3/1/2 4/x/1",
            "f 1/1/1 2/2/1",
            "f 9 1 2",
        );

        // Action
        const mesh = meshes(resources, file)[0]!;

        // Assert
        expect(mesh.getNumTriangles()).toBe(6);
        expectClose(position(mesh, 1, 2), [0, 1, 0]);
        expect(uv(mesh, 0, 0)).toEqual([0, 0]);
        expectClose(normal(mesh, 0, 0), [0, 0, 0]);
        expect(uv(mesh, 2, 1)).toEqual([0.75, 1]);
        expectClose(normal(mesh, 2, 1), [0, 0, 0]);
        expect(uv(mesh, 3, 1)).toEqual([0, 0]);
        expectClose(normal(mesh, 3, 0), [0, 1, 0]);
        expect(uv(mesh, 4, 0)).toEqual([0.75, 1]);
        expectClose(normal(mesh, 4, 0), [0, 0, 1]);
        expect(uv(mesh, 4, 2)).toEqual([0, 0]);
        expectClose(position(mesh, 5, 0), [0, 0, 0]);
    });

    it("given_repeatedCorners_when_reading_then_sharesTheirVertexes", () => {
        // 1. Arrange
        const resources = new Resources();
        const file = resources.write(
            "square.obj",
            "v 0 0 0",
            "v 1 0 0",
            "v 1 1 0",
            "v 0 1 0",
            "vn 0 0 1",
            "f 1//1 2//1 3//1 4//1",
            "f 1 2 3",
        );

        // Action
        const mesh = meshes(resources, file)[0]!;

        // Assert
        expect(mesh.getNumTriangles()).toBe(3);
        expect(mesh.getNumVertices()).toBe(7);
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3, 4, 5, 6]);
    });

    it("given_objects_when_reading_then_sharesThePositionsAndSkipsEmptyOnes", () => {
        // 1. Arrange
        const resources = new Resources();
        const file = resources.write(
            "objects.obj",
            "# objects",
            "g named",
            "o first",
            "v 0 0 0",
            "v 1 0 0",
            "v 0 1 0",
            "f 1 2 3",
            "g",
            "s 1",
            "o empty",
            "o last",
            "v 0 0 1",
            "f 1 2 4",
        );

        // Action
        const list = meshes(resources, file);

        // Assert
        expect(list.map((mesh) => mesh.getName())).toEqual(["first", "last"]);
        expectClose(position(list[1]!, 0, 2), [0, 0, 1]);
        expect(list[0]!.getMaterials()!.map((material) => material.getName())).toEqual(["default obj material"]);
        expect(list[0]!.getMaterialRanges()).toEqual([[0, 0]]);
    });

    it("given_fileWithoutPositions_when_reading_then_hasNoMeshes", () => {
        // 1. Arrange
        const resources = new Resources();
        const file = resources.write("empty.obj", "g nothing", "usemtl none");

        // Action
        const list = meshes(resources, file);

        // Assert
        expect(list).toEqual([]);
    });

    it("given_materialLibrary_when_reading_then_usesItsMaterials", () => {
        // 1. Arrange
        const resources = new Resources();
        resources.write(
            "lib.mtl",
            "Kd 0.1 0.2 0.3",
            "newmtl red",
            "Kd 1 0 0",
            "Ka 0.1 0.1 0.1",
            "Ks 0.5 0.5 0.5",
            "Ns 20",
            "d 0.5",
            "newmtl blue",
            "Ke 0.2 0.2 0.2",
            "Tf 0.3 0.3 0.3",
            "Ni 1.5",
            "Tr 0.25",
            "illum 2",
            "map_Kd none.png",
            "newmtl teal",
            "Kt 0 0.5 0.5",
        );
        const file = resources.write(
            "material.obj",
            "mtllib lib.mtl",
            "v 0 0 0",
            "v 1 0 0",
            "v 0 1 0",
            "usemtl red",
            "f 1 2 3",
            "usemtl missing",
            "f 1 2 3",
            "usemtl blue",
            "f 1 2 3",
            "usemtl teal",
            "g second",
            "f 3 2 1",
        );

        // Action
        const list = meshes(resources, file);

        // Assert
        const materials = list[0]!.getMaterials()!;
        expect(materials.map((material) => material.getName())).toEqual([
            "red",
            "VSDK_default_material",
            "blue",
            "teal",
        ]);
        const red = materials[0]!;
        expect([red.getDiffuse().r(), red.getDiffuse().g(), red.getDiffuse().b()]).toEqual([1, 0, 0]);
        expect(red.getAmbient().r()).toBeCloseTo(0.1, 7);
        expect(red.getSpecular().g()).toBe(0.5);
        expect(red.getPhongExponent()).toBe(20);
        expect(red.getOpacity()).toBe(0.5);
        expect(red.isDoubleSided()).toBe(false);
        const blue = materials[2]!;
        expect(blue.getEmission().r()).toBeCloseTo(0.2, 7);
        expect(blue.getTransmittance().g()).toBeCloseTo(0.3, 7);
        expect(blue.getIndexOfRefraction()).toBe(1.5);
        expect(blue.getOpacity()).toBe(0.75);
        expect(materials[3]!.getTransmittance().b()).toBe(0.5);
        expect(list[0]!.getMaterialRanges()).toEqual([
            [0, 0],
            [1, 0],
            [2, 1],
            [3, 2],
            [3, 3],
        ]);
        const first = list[1]!.getMaterials()![0]!;
        expect(first.getName()).toBe("default");
        expect(first.getDiffuse().b()).toBeCloseTo(0.3, 7);
    });

    it("given_missingLibrary_when_reading_then_usesDefaultMaterials", () => {
        // 1. Arrange
        const resources = new Resources();
        const file = resources.write(
            "nolib.obj",
            "mtllib absent.mtl",
            "usemtl red",
            "v 0 0 0",
            "v 1 0 0",
            "v 0 1 0",
            "f 1 2 3",
        );

        // Action
        const mesh = meshes(resources, file)[0]!;

        // Assert
        expect(mesh.getMaterials()).toHaveLength(1);
        expect(mesh.getMaterials()![0]!.getName()).toBe("VSDK_default_material");
    });

    it("given_libraryWithoutDefaultLines_when_readingWithoutUsemtl_then_usesItsFirstNamedMaterial", () => {
        // 1. Arrange
        const resources = new Resources();
        resources.write(
            "named.mtl",
            "# only named materials",
            "newmtl gray",
            "Kd 0.8 0.8 0.8",
            "newmtl red",
            "Kd 1 0 0",
        );
        const file = resources.write("nousemtl.obj", "mtllib named.mtl", "v 0 0 0", "v 1 0 0", "v 0 1 0", "f 1 2 3");

        // Action
        const mesh = meshes(resources, file)[0]!;

        // Assert
        expect(mesh.getMaterials()!.map((material) => material.getName())).toEqual(["gray"]);
        expect(mesh.getMaterials()![0]!.getDiffuse().r()).toBeCloseTo(0.8, 7);
    });

    it("given_brokenFiles_when_reading_then_throws", () => {
        // 1. Arrange
        const resources = new Resources();
        const lines = ["v 1 2", "vn 1 x 2", "vt 1", "usemtl", "mtllib", "usemap"];
        resources.write("broken.mtl", "newmtl red", "Kd 1 0");
        const brokenLibrary = resources.write("library.obj", "mtllib broken.mtl");
        resources.write("number.mtl", "Ns x");
        const brokenNumber = resources.write("number.obj", "mtllib number.mtl");

        for (const line of lines) {
            const file = resources.write("broken.obj", line);

            // Action
            const error = thrown(() => read(resources, file));

            // Assert
            expect(error, line).toBeInstanceOf(IOException);
            expect(error.message).toContain('"' + line + '" is malformed');
        }
        expect(thrown(() => read(resources, brokenLibrary)).message).toContain('"Kd 1 0" is malformed');
        expect(thrown(() => read(resources, brokenNumber)).message).toContain('"Ns x" is malformed');
        expect(thrown(() => read(resources, "objects/absent.obj"))).toBeInstanceOf(IOException);
    });
});
