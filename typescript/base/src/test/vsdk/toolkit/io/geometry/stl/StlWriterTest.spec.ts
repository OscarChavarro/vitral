import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { Float } from "java/lang/Float.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { _PolyhedralBoundedSolidLoop } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { StlWriter } from "vsdk/toolkit/io/geometry/stl/StlWriter.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/io/geometry/stl/StlWriterTest.java`.
AssertJ's `isCloseTo(e, offset(t))` is |a - e| <= t, and
`assertThatThrownBy(...).isInstanceOf(C).hasMessageContaining(s)` checks the
class and that the message contains `s`.
*/
describe("StlWriterTest", () => {
    const EPSILON = 1.0e-5;

    interface Facet {
        normal: Vector3Dd;
        vertex0: Vector3Dd;
        vertex1: Vector3Dd;
        vertex2: Vector3Dd;
        attributeByteCount: number;
    }

    interface ParsedStl {
        header: string;
        triangleCount: number;
        facets: Facet[];
    }

    function readVector(input: ByteArrayInputStream): Vector3Dd {
        return new Vector3Dd(
            FilePersistenceElement.readFloatLE(input),
            FilePersistenceElement.readFloatLE(input),
            FilePersistenceElement.readFloatLE(input),
        );
    }

    function parseBinaryStl(bytes: Uint8Array): ParsedStl {
        const input = new ByteArrayInputStream(bytes);
        const headerBytes = new Uint8Array(80);
        FilePersistenceElement.readBytes(input, headerBytes);
        const triangleCount = FilePersistenceElement.readLongLE(input);
        const facets: Facet[] = [];

        let i: number;
        for (i = 0; i < triangleCount; i++) {
            const normal = readVector(input);
            const a = readVector(input);
            const b = readVector(input);
            const c = readVector(input);
            const attributeByteCount = FilePersistenceElement.readSignedShortLE(input);
            facets.push({ normal, vertex0: a, vertex1: b, vertex2: c, attributeByteCount });
        }

        // new String(headerBytes).trim(): Java's trim removes the code points up to U+0020
        let header = "";
        for (const byte of headerBytes) header += String.fromCharCode(byte);
        // eslint-disable-next-line no-control-regex
        header = header.replace(/^[\u0000- ]+|[\u0000- ]+$/g, "");
        return { header, triangleCount, facets };
    }

    function assertVectorClose(actual: Vector3Dd, expected: Vector3Dd, epsilon: number): void {
        expect(actual.epsilonEquals(expected, epsilon)).toBe(true);
    }

    function asFloatKey(vector: Vector3Dd): string {
        return (
            Float.floatToIntBits(Math.fround(vector.x())) +
            "," +
            Float.floatToIntBits(Math.fround(vector.y())) +
            "," +
            Float.floatToIntBits(Math.fround(vector.z()))
        );
    }

    function edgeKey(a: Vector3Dd, b: Vector3Dd): string {
        const aKey = asFloatKey(a);
        const bKey = asFloatKey(b);
        // String.compareTo on these ASCII keys is the UTF-16 order of `<`
        if (aKey <= bKey) {
            return aKey + "|" + bKey;
        }
        return bKey + "|" + aKey;
    }

    function increment(counts: Map<string, number>, key: string): void {
        counts.set(key, (counts.get(key) ?? 0) + 1);
    }

    function countBoundaryEdges(stl: ParsedStl): number {
        const edgeCounts = new Map<string, number>();
        let i: number;
        for (i = 0; i < stl.facets.length; i++) {
            const facet = stl.facets[i]!;
            increment(edgeCounts, edgeKey(facet.vertex0, facet.vertex1));
            increment(edgeCounts, edgeKey(facet.vertex1, facet.vertex2));
            increment(edgeCounts, edgeKey(facet.vertex2, facet.vertex0));
        }

        let boundaryEdges = 0;
        for (const count of edgeCounts.values()) {
            if (count === 1) {
                boundaryEdges++;
            }
        }
        return boundaryEdges;
    }

    function expectThrown(
        action: () => void,
        type: abstract new (...args: never[]) => Error,
        ...fragments: string[]
    ): void {
        let thrown: unknown = null;
        try {
            action();
        } catch (error) {
            thrown = error;
        }
        expect(thrown).toBeInstanceOf(type);
        for (const fragment of fragments) expect((thrown as Error).message).toContain(fragment);
    }

    it("given_boxSolid_when_exporting_then_writesBinaryStlWithTwelveFacets", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const output = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, output);

        // Assert
        const bytes = output.toByteArray();
        expect(bytes.length).toBe(84 + 12 * 50);

        const stl = parseBinaryStl(bytes);
        expect(stl.triangleCount).toBe(12);
        expect(stl.facets).toHaveLength(12);
        expect(stl.header).toContain("Vitral");

        let i: number;
        for (i = 0; i < stl.facets.length; i++) {
            const facet = stl.facets[i]!;
            expect(facet.attributeByteCount).toBe(0);
            expect(Math.abs(facet.normal.length() - 1.0)).toBeLessThanOrEqual(1.0e-4);

            const cross = facet.vertex1.subtract(facet.vertex0).crossProduct(facet.vertex2.subtract(facet.vertex0));
            expect(cross.length()).toBeGreaterThan(0.0);
            expect(cross.normalized().dotProduct(facet.normal)).toBeGreaterThan(0.999);
        }
    });

    it("given_sameSolid_when_exportingWithScaleFactor_then_verticesScaleAndNormalsStayEqual", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const unscaledOutput = new ByteArrayOutputStream();
        const scaledOutput = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, unscaledOutput, 1.0);
        StlWriter.exportSolid(solid, scaledOutput, 1000.0);

        // Assert
        const unscaled = parseBinaryStl(unscaledOutput.toByteArray());
        const scaled = parseBinaryStl(scaledOutput.toByteArray());

        expect(scaled.triangleCount).toBe(unscaled.triangleCount);
        let i: number;
        for (i = 0; i < unscaled.facets.length; i++) {
            const a = unscaled.facets[i]!;
            const b = scaled.facets[i]!;
            assertVectorClose(b.normal, a.normal, EPSILON);
            assertVectorClose(b.vertex0, a.vertex0.multiply(1000.0), 1.0e-3);
            assertVectorClose(b.vertex1, a.vertex1.multiply(1000.0), 1.0e-3);
            assertVectorClose(b.vertex2, a.vertex2.multiply(1000.0), 1.0e-3);
        }
    });

    it("given_rotatedSolid_when_exporting_then_preservesOriginalVertexPositionsAndClosedEdges", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        let rotation = new Matrix4x4d();
        rotation = rotation.eulerAnglesRotation(0.37, 0.41, 0.19);

        const output = new ByteArrayOutputStream();

        // Action
        PolyhedralBoundedSolidModeler.applyTransformation(solid, rotation);

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)).toBe(true);

        // Action
        StlWriter.exportSolid(solid, output);

        const stl = parseBinaryStl(output.toByteArray());
        const expectedVertices: string[] = [];
        let i: number;
        for (i = 0; i < solid.getVerticesList().size(); i++) {
            expectedVertices.push(asFloatKey(solid.getVerticesList().get(i).getPosition()));
        }

        // Assert
        for (i = 0; i < stl.facets.length; i++) {
            const facet = stl.facets[i]!;
            expect(expectedVertices).toContain(asFloatKey(facet.vertex0));
            expect(expectedVertices).toContain(asFloatKey(facet.vertex1));
            expect(expectedVertices).toContain(asFloatKey(facet.vertex2));
        }
        expect(countBoundaryEdges(stl)).toBe(0);
    });

    it("given_boxWithThroughHole_when_exporting_then_triangulatesFacesWithHolesAndStaysClosed", () => {
        // 1. Arrange
        // The top and bottom faces have an inner loop, the square of the hole
        const solid = PolyhedralBoundedSolidModeler.setOp(
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(2.0, 2.0, 2.0, 0.0, 0.0, 0.0),
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 3.0, 0.0, 0.0, 0.0),
            PolyhedralBoundedSolidModeler.SUBTRACT,
        );
        const output = new ByteArrayOutputStream();

        // Action
        StlWriter.exportSolid(solid, output);

        // Assert
        // 8 triangles on each face with a hole, 2 on each of the 8 walls
        const stl = parseBinaryStl(output.toByteArray());
        expect(stl.triangleCount).toBe(32);
        expect(countBoundaryEdges(stl)).toBe(0);
        let i: number;
        for (i = 0; i < stl.facets.length; i++) {
            const facet = stl.facets[i]!;
            const cross = facet.vertex1.subtract(facet.vertex0).crossProduct(facet.vertex2.subtract(facet.vertex0));
            expect(cross.normalized().dotProduct(facet.normal)).toBeGreaterThan(0.999);
            const center = facet.vertex0
                .add(facet.vertex1)
                .add(facet.vertex2)
                .multiply(1.0 / 3.0);
            const insideHole = Math.abs(center.x()) < 0.5 - EPSILON && Math.abs(center.y()) < 0.5 - EPSILON;
            expect(insideHole, `facet ${i} covers the hole`).toBe(false);
        }
    });

    it("given_invalidScaleFactor_when_exporting_then_rejectsArgument", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(solid, output, 0.0), IllegalArgumentException, "scaleFactor");
    });

    it("given_nullSolidOrStream_when_exporting_then_rejectsArgument", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(null, output), IllegalArgumentException, "solid");
        expectThrown(() => StlWriter.exportSolid(solid, null), IllegalArgumentException, "outputStream");
    });

    it("given_scaleFactorBeyondTheFloatRange_when_exporting_then_rejectsWithoutWriting", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(solid, output, 1.0e300), IllegalStateException, "32-bit float");
        expect(output.size()).toBe(0);
    });

    it("given_solidWithCollapsedEdge_when_exporting_then_reportsDegenerateEdge", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const edge = solid.getEdgesList().get(0);
        const start = edge.getRightHalf()!.getStartingVertex();
        const end = edge.getLeftHalf()!.getStartingVertex();
        end.setPosition(start.getPosition());
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(solid, output), IllegalStateException, "edge", "degenerate");
    });

    it("given_solidWithNonPlanarFace_when_exporting_then_reportsFaceCoplanarityFailure", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const face = solid.getPolygonsList().get(0);
        const halfEdge = face.getBoundariesList().get(0).getBoundaryStartHalfEdge()!;
        const vertex = halfEdge.getStartingVertex();
        vertex.setPosition(vertex.getPosition().withZ(vertex.getPosition().z() + 0.25));
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(solid, output), IllegalStateException, "not coplanar");
    });
    it("given_faceWithTwoLoopsOnTheSameBoundary_when_exporting_then_reportsInvalidLoops", () => {
        // 1. Arrange
        const solid = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        const face = solid.getPolygonsList().get(0);
        const copy = new _PolyhedralBoundedSolidLoop(face);
        copy.setBoundaryStartHalfEdge(face.getBoundariesList().get(0).getBoundaryStartHalfEdge());
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(solid, output), IllegalStateException, "invalid face loop geometry");
        expect(output.size()).toBe(0);
    });

    it("given_solidThatIsNotClosed_when_exporting_then_reportsNonManifoldSolid", () => {
        // 1. Arrange
        // A face is removed, and an edge loses one of its half edges
        const withoutFace = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        withoutFace.getPolygonsList().remove(withoutFace.getPolygonsList().size() - 1);
        const withoutHalfEdge = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        withoutHalfEdge.getEdgesList().get(0).setLeftHalf(null);
        const output = new ByteArrayOutputStream();

        // Action / Assert
        expectThrown(() => StlWriter.exportSolid(withoutFace, output), IllegalStateException, "validateIntermediate");
        expectThrown(
            () => StlWriter.exportSolid(withoutHalfEdge, output),
            IllegalStateException,
            "validateIntermediate",
        );
        expect(output.size()).toBe(0);
    });
});
