// Port of java/base/src/test/vsdk/toolkit/io/geometry/vtk/ReaderVtkTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { TriangleStripMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleStripMesh";
import { Sphere } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/Sphere";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { EnvironmentPersistence as Writers } from "@vitral/base/vsdk/toolkit/io/geometry/EnvironmentPersistence";
import { File } from "../../../../../../main/java/io/File.js";
import { EnvironmentPersistence } from "../../../../../../main/vsdk/toolkit/io/geometry/EnvironmentPersistence.js";
import { TEMP_DIR, VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

/** AssertJ `isCloseTo(expected, within(tolerance))`. */
function expectCloseTo(actual: number, expected: number, tolerance: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(tolerance);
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

function importBytes(bytes: Uint8Array): SimpleScene {
    const file = TEMP_DIR + "reader_vtk_" + process.pid + ".vtk";
    const scene = new SimpleScene();

    fs.writeFileSync(file, bytes);
    try {
        EnvironmentPersistence.importEnvironment(new File(file), scene);
    } finally {
        fs.rmSync(file, { force: true });
    }
    return scene;
}

/** Binary VTK file: text lines, and int or float arrays. */
class VtkFile {
    private readonly bytes: number[] = [];

    public line(text: string): VtkFile {
        this.bytes.push(...new TextEncoder().encode(text + "\n"));
        return this;
    }

    public ints(...values: number[]): VtkFile {
        const view = new DataView(new ArrayBuffer(4));
        for (const value of values) {
            view.setInt32(0, value);
            this.bytes.push(...new Uint8Array(view.buffer));
        }
        return this.line("");
    }

    public floats(...values: number[]): VtkFile {
        const view = new DataView(new ArrayBuffer(4));
        for (const value of values) {
            view.setFloat32(0, value);
            this.bytes.push(...new Uint8Array(view.buffer));
        }
        return this.line("");
    }

    public static polyData(): VtkFile {
        return new VtkFile().line("# vtk DataFile Version 3.0").line("test").line("BINARY").line("DATASET POLYDATA");
    }

    public toBytes(): Uint8Array {
        return new Uint8Array(this.bytes);
    }
}

const SQUARE = [0, 0, 0, 1000, 0, 0, 1000, 1000, 0, 0, 1000, 0];

describe("ReaderVtkTest", () => {
    it("given_meshWrittenByWriterVtk_when_importing_then_keepsItsGeometry", () => {
        // 1. Arrange
        const original = new SimpleScene();
        EnvironmentPersistence.importEnvironment(new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/box.3ds"), original);
        const box = original.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        const sphere = new SimpleBody();
        sphere.setGeometry(new Sphere(1.0));
        original.getSimpleBodies().add(0, sphere);
        original.getSimpleBodies().add(original.getSimpleBodies().get(1));
        const written = new ByteArrayOutputStream();

        // Action
        Writers.exportEnvironmentVtk(written, original);
        const scene = importBytes(written.toByteArray());

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(1);
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual(Array.from(box.getTriangleIndexes()!));
        const positions = box.getVertexPositions()!;
        for (let i = 0; i < positions.length; i++) {
            expectCloseTo(mesh.getVertexPositions()![i]!, positions[i]!, 1.0e-5);
            expectCloseTo(mesh.getVertexNormals()![i]!, box.getVertexNormals()![i]!, 1.0e-6);
        }
        expectCloseTo(mesh.getTriangleNormals()![2]!, -1.0, 1.0e-9);
    });

    it("given_stripsAndPolygons_when_importing_then_addsABodyForEach", () => {
        // 1. Arrange
        const file = VtkFile.polyData()
            .line("POINTS 4 float")
            .floats(...SQUARE)
            .line("TRIANGLE_STRIPS 1 5")
            .ints(4, 0, 1, 3, 2)
            .line("POLYGONS 2 9")
            .ints(4, 0, 1, 2, 3, 3, 0, 2, 3)
            .line("CELL_DATA 2")
            .toBytes();

        // Action
        const scene = importBytes(file);

        // Assert
        expect(scene.getSimpleBodies().size()).toBe(2);
        const strips = scene.getSimpleBodies().get(0).getGeometry() as TriangleStripMesh;
        expect(strips.getStrips()![0]).toEqual([0, 1, 3, 2]);
        const mesh = scene.getSimpleBodies().get(1).getGeometry() as TriangleMesh;
        expect(mesh.getVertexPositions()![3]).toBe(1.0);
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2, 0, 2, 3, 0, 2, 3]);
        expectCloseTo(mesh.getVertexNormals()![2]!, 1.0, 1e-9);
    });

    it("given_wrongFiles_when_importing_then_throws", () => {
        // 1. Arrange
        const files = [
            new VtkFile().line("solid stl").toBytes(),
            new VtkFile().line("# vtk DataFile Version 3.0").line("t").line("ASCII").toBytes(),
            new VtkFile().line("# vtk DataFile Version 3.0").line("t").line("BINARY").line("POINTS 1 float").toBytes(),
            VtkFile.polyData().line("POINTS 1 double").toBytes(),
            VtkFile.polyData().line("POINTS").toBytes(),
            VtkFile.polyData().line("POLYGONS 1 many").toBytes(),
            VtkFile.polyData().line("POINT_DATA 1").line("SCALARS s float").toBytes(),
            VtkFile.polyData().line("LINES 1 3").toBytes(),
        ];
        const problems = [
            "bad header",
            "ASCII mode",
            "without DATASET",
            "not of type float",
            "misses its size",
            "has the size many",
            "only NORMALS",
            '"LINES 1 3" is not supported',
        ];

        files.forEach((file, i) => {
            // Action
            const error = thrown(() => importBytes(file));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            expect(error.message, "case " + i).toContain(problems[i]!);
        });
    });
});
