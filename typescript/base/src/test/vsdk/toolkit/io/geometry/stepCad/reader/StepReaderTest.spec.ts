// Port of java/base/src/test/vsdk/toolkit/io/geometry/stepCad/reader/StepReaderTest.java.
// Java's given_file_when_reading_then_readsIt tests the readSolid(File)
// overload, which this package does not carry (see StepReader), so it has
// no counterpart here.
import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { StepLengthUnit } from "vsdk/toolkit/io/geometry/stepCad/StepLengthUnit.js";
import { StepReader } from "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.js";
import { StepSolidFixtures } from "../StepSolidFixtures.js";

const { box, frame, positions, read, write } = StepSolidFixtures;

/** The exception that the action throws. */
function thrown(action: () => unknown): Error {
    try {
        action();
    } catch (e) {
        return e as Error;
    }
    throw new Error("No exception was thrown");
}

/** The text of the entity with the id. */
function entity(text: string, id: number): string {
    const m = new RegExp("\n#" + id + "=([^;]*);").exec(text);
    expect(m, "entity #" + id).not.toBeNull();
    return m![1]!;
}

function references(text: string): number[] {
    return Array.from(text.matchAll(/#(\d+)/g), (m) => Number.parseInt(m[1]!, 10));
}

/**
Writes the first ADVANCED_FACE with the opposite sense: same_sense .F., its
oriented edges in the reverse order and each of the other orientation. It is
the same face.
*/
function withFirstFaceReversed(text: string): string {
    const face = /\n(#\d+)=ADVANCED_FACE\('',\((#\d+)\)(,#\d+),\.T\.\);/.exec(text);
    expect(face).not.toBeNull();
    const boundId = Number.parseInt(face![2]!.substring(1), 10);
    const loopId = references(entity(text, boundId))[0]!;
    const loop = entity(text, loopId);
    const edges = references(loop);
    let result = text.replace(face![0], "\n" + face![1] + "=ADVANCED_FACE('',(" + face![2] + ")" + face![3] + ",.F.);");
    const reversed = edges.map((id) => "#" + id).reverse();
    result = result.replace(
        "\n#" + loopId + "=" + loop + ";",
        "\n#" + loopId + "=EDGE_LOOP('',(" + reversed.join(",") + "));",
    );
    for (const edgeId of edges) {
        const edge = entity(result, edgeId);
        const other = edge.endsWith(".T.)") ? edge.replace(",.T.)", ",.F.)") : edge.replace(",.F.)", ",.T.)");
        result = result.replace("\n#" + edgeId + "=" + edge + ";", "\n#" + edgeId + "=" + other + ";");
    }
    return result;
}

describe("StepReaderTest", () => {
    it("given_writtenSolids_when_readingBack_then_hasTheirVerticesAndFaces", () => {
        for (const unit of StepLengthUnit.values()) {
            for (const solid of [box(), frame()]) {
                // 1. Arrange
                const text = write(solid, "solid", unit);

                // Action
                const back: PolyhedralBoundedSolid = read(text);

                // Assert
                expect(positions(back), unit.name()).toEqual(positions(solid));
                expect(back.getPolygonsList().size()).toBe(solid.getPolygonsList().size());
                expect(back.getEdgesList().size()).toBe(solid.getEdgesList().size());
                expect(back.getMaxVertexId()).toBe(back.getVerticesList().size());
                expect(back.getMaxFaceId()).toBe(back.getPolygonsList().size());
                expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(back, false)).toBe(true);
            }
        }
    });

    it("given_writtenBox_when_readingBack_then_numbersInTheOrderOfTheFile", () => {
        // 1. Arrange
        const text = write(box(), "box", StepLengthUnit.METERS);

        // Action
        const back = read(text);

        // Assert
        for (let i = 0; i < back.getVerticesList().size(); i++) {
            const vertex = back.getVerticesList().get(i);
            expect(vertex.getId()).toBe(i + 1);
            expect(vertex.getEmanatingHalfEdge()!.getStartingVertex()).toBe(vertex);
        }
        expect(back.getEdgesList().get(0).getRightHalf()!.getStartingVertex().getId()).toBe(1);
    });

    it("given_faceWithTheOppositeSense_when_reading_then_buildsTheSameSolid", () => {
        // 1. Arrange
        const text = write(box(), "box", StepLengthUnit.METERS);
        const reversed = withFirstFaceReversed(text);

        // Action
        const back = read(reversed);

        // Assert
        expect(reversed).not.toBe(text);
        expect(reversed).toContain(",.F.);");
        const same = read(text);
        expect(positions(back)).toEqual(positions(same));
        const loop = back.getPolygonsList().get(0).getBoundariesList().get(0);
        const sameLoop = same.getPolygonsList().get(0).getBoundariesList().get(0);
        for (let i = 0; i < loop.getHalfEdgesList().size(); i++) {
            expect(loop.getHalfEdgesList().get(i).getStartingVertex().getPosition()).toEqual(
                sameLoop.getHalfEdgesList().get(i).getStartingVertex().getPosition(),
            );
        }
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(back, false)).toBe(true);
    });

    it("given_siPrefixes_when_reading_then_scalesToMetres", () => {
        // 1. Arrange
        const text = write(box(), "box", StepLengthUnit.METERS);
        const prefixes = [
            ".ATTO.",
            ".FEMTO.",
            ".PICO.",
            ".NANO.",
            ".MICRO.",
            ".MILLI.",
            ".CENTI.",
            ".DECI.",
            ".DECA.",
            ".HECTO.",
            ".KILO.",
            ".MEGA.",
            ".GIGA.",
            ".TERA.",
            ".OTHER.",
        ];
        const scales = [1e-18, 1e-15, 1e-12, 1e-9, 1e-6, 1e-3, 1e-2, 1e-1, 1e1, 1e2, 1e3, 1e6, 1e9, 1e12, 1];

        prefixes.forEach((prefix, i) => {
            // Action
            const back = read(text.replace("SI_UNIT($,.METRE.)", "SI_UNIT(" + prefix + ",.METRE.)"));

            // Assert
            let top = 0;
            for (let v = 0; v < back.getVerticesList().size(); v++) {
                top = Math.max(top, back.getVerticesList().get(v).getPosition().z());
            }
            expect(top, prefix).toBe(3.0 * scales[i]!);
        });
    });

    it("given_brokenFiles_when_reading_then_throws", () => {
        // 1. Arrange
        const text = write(box(), "box", StepLengthUnit.METERS);
        const brepId = Number.parseInt(/\n#(\d+)=MANIFOLD_SOLID_BREP/.exec(text)![1]!, 10);
        const shell = entity(text, references(entity(text, brepId))[0]!);
        const withoutAFace = text.replace(shell, shell.replace(/\(#\d+,/, "("));
        const vertexPointId = Number.parseInt(/\n#(\d+)=VERTEX_POINT/.exec(text)![1]!, 10);
        const pointId = references(entity(text, vertexPointId))[0]!;
        const point = "\n#" + pointId + "=" + entity(text, pointId) + ";";
        const cases = [
            text.replace("DATA;", "DAT;"),
            text.substring(0, text.lastIndexOf("ENDSEC;")),
            text.replaceAll("MANIFOLD_SOLID_BREP", "BREP_WITH_VOIDS"),
            text.replaceAll("CLOSED_SHELL", "OPEN_SHELL"),
            text.replaceAll(point, "\n"),
            withoutAFace,
        ];
        const problems = [
            "'DATA;'",
            "'ENDSEC;'",
            "no MANIFOLD_SOLID_BREP",
            "is OPEN_SHELL",
            "was not found",
            "exactly two ORIENTED_EDGEs",
        ];

        cases.forEach((broken, i) => {
            // Action
            const error = thrown(() => read(broken));

            // Assert
            expect(error.message, problems[i]).toContain(problems[i]);
        });
        expect(thrown(() => StepReader.readSolid(null))).toBeInstanceOf(IllegalArgumentException);
    });
});
