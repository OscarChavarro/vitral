// Port of java/base/src/test/vsdk/toolkit/io/geometry/gts/ReaderGtsTest.java
import * as fs from "node:fs";
import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import type { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { EnvironmentPersistence as Writers } from "@vitral/base/vsdk/toolkit/io/geometry/EnvironmentPersistence";
import { File } from "../../../../../../main/java/io/File.js";
import { EnvironmentPersistence } from "../../../../../../main/vsdk/toolkit/io/geometry/EnvironmentPersistence.js";
import { ReaderGts } from "../../../../../../main/vsdk/toolkit/io/geometry/gts/ReaderGts.js";
import { TEMP_DIR, VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

function path(): string {
    return TEMP_DIR + "reader_gts_" + process.pid + ".gts";
}

function importText(text: string): SimpleScene {
    const file = path();
    const scene = new SimpleScene();

    fs.writeFileSync(file, text);
    try {
        ReaderGts.importEnvironment(new File(file), scene);
    } finally {
        fs.rmSync(file, { force: true });
    }
    return scene;
}

describe("ReaderGtsTest", () => {
    it("given_meshWrittenByWriterGts_when_importing_then_hasTheSameTriangles", () => {
        // 1. Arrange
        const original = new SimpleScene();
        EnvironmentPersistence.importEnvironment(new File(VITRAL_REPOSITORY_ROOT + "/etc/geometry/box.3ds"), original);
        const box = original.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        const file = path();
        const written = new ByteArrayOutputStream();
        Writers.exportEnvironmentGts(written, original);
        fs.writeFileSync(file, written.toByteArray());
        const scene = new SimpleScene();

        // Action
        try {
            EnvironmentPersistence.importEnvironment(new File(file), scene);
        } finally {
            fs.rmSync(file, { force: true });
        }

        // Assert
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(Array.from(mesh.getVertexPositions()!)).toEqual(Array.from(box.getVertexPositions()!));
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual(Array.from(box.getTriangleIndexes()!));
        expect(mesh.getVertexNormals()).not.toBeNull();
    });

    it("given_commentsAndTabs_when_importing_then_skipsTheComments", () => {
        // 1. Arrange
        const text =
            "# a tetrahedron side\n3\t3\t1 GtsSurface\n\n" + "0 0 0\n1 0 0\n# vertex 3\n0 1 0\n1 2\n2 3\n3 1\n1 2 3\n";

        // Action
        const scene = importText(text);

        // Assert
        const mesh = scene.getSimpleBodies().get(0).getGeometry() as TriangleMesh;
        expect(Array.from(mesh.getTriangleIndexes()!)).toEqual([0, 1, 2]);
    });

    it("given_malformedFiles_when_importing_then_throwsWithTheLine", () => {
        // 1. Arrange
        const surface = "3 3 1\n0 0 0\n1 0 0\n0 1 0\n1 2\n2 3\n3 1\n";
        const texts = [
            "3 3\n",
            "3 x 1\n",
            "3 3 1\n0 0 zero\n",
            surface,
            surface + "1 2 4\n",
            "4 4 1\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n1 2\n3 4\n2 3\n3 1\n1 2 3\n",
        ];
        const problems = [
            "GTS line 1 has 2 values instead of 3",
            '"x" where an integer is expected',
            '"zero" where a number is expected',
            "GTS file ends at line 8",
            "refers to edge 4 of 3",
            "two edges without a common vertex",
        ];

        texts.forEach((text, i) => {
            // Action
            const error = thrown(() => importText(text));

            // Assert
            expect(error, "case " + i).toBeInstanceOf(IOException);
            expect(error.message, "case " + i).toContain(problems[i]!);
        });
    });
});
