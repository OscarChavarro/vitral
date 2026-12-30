import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidStructuralCopy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.js";
import {
    type PolyhedralBoundedSolidDescriptor,
    PolyhedralBoundedSolidTransfer,
} from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTransfer.js";
import { SimpleTestGeometryLibrary } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Calligraphic2DBuffer } from "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.js";
import { HiddenLineRenderer } from "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.js";

/**
Round trip of the `PolyhedralBoundedSolidDescriptor` that carries a solid to
the workers of `ParallelHiddenLineRenderer` (no Java counterpart: Java threads
share the solid; required by step 4 of doc/appelParalelizationPlan.md). A
solid rebuilt from its descriptor, after a structured clone as a worker gets
it, is the one `PolyhedralBoundedSolidStructuralCopy` makes: the same nodes,
identifiers, list order and references, the same position bits, and the
same hidden lines.
*/

/** The topology and geometry of a solid, by position of each node in its list */
function structure(solid: PolyhedralBoundedSolid): unknown {
    const vertices = solid.getVerticesList();
    const edges = solid.getEdgesList();
    const indexOf = <T>(list: { size(): number; get(i: number): T }, value: T | null): number => {
        for (let i = 0; i < list.size(); i++) {
            if (list.get(i) === value) {
                return i;
            }
        }
        return -1;
    };
    const faces: unknown[] = [];
    for (let i = 0; i < solid.getPolygonsList().size(); i++) {
        const face = solid.getPolygonsList().get(i)!;
        const loops: unknown[] = [];
        for (let j = 0; j < face.getBoundariesList().size(); j++) {
            const loop = face.getBoundariesList().get(j)!;
            const halfEdges: unknown[] = [];
            for (let k = 0; k < loop.getHalfEdgesList().size(); k++) {
                const he = loop.getHalfEdgesList().get(k)!;
                halfEdges.push([
                    he.getId(),
                    indexOf(vertices, he.getStartingVertex()),
                    indexOf(edges, he.getParentEdge()),
                ]);
            }
            loops.push([halfEdges, indexOf(loop.getHalfEdgesList(), loop.getBoundaryStartHalfEdge())]);
        }
        faces.push([face.getId(), loops]);
    }
    const vertexRecords: unknown[] = [];
    for (let i = 0; i < vertices.size(); i++) {
        const v = vertices.get(i)!;
        const he = v.getEmanatingHalfEdge();
        vertexRecords.push([
            v.getId(),
            Array.from(
                new Uint32Array(
                    new Float64Array([v.getPosition().x(), v.getPosition().y(), v.getPosition().z()]).buffer,
                ),
            ),
            he === null
                ? null
                : [he.getParentLoop().getParentFace().getId(), indexOf(he.getParentLoop().getHalfEdgesList(), he)],
        ]);
    }
    const edgeRecords: unknown[] = [];
    for (let i = 0; i < edges.size(); i++) {
        const e = edges.get(i)!;
        const half = (he: ReturnType<typeof e.getLeftHalf>): unknown =>
            he === null
                ? null
                : [he.getParentLoop().getParentFace().getId(), indexOf(he.getParentLoop().getHalfEdgesList(), he)];
        edgeRecords.push([e.getId(), half(e.getLeftHalf()), half(e.getRightHalf())]);
    }
    return {
        vertices: vertexRecords,
        edges: edgeRecords,
        faces,
        maxVertexId: solid.getMaxVertexId(),
        maxFaceId: solid.getMaxFaceId(),
        valid: solid.isValid(),
    };
}

function roundTrip(solid: PolyhedralBoundedSolid): PolyhedralBoundedSolid {
    const descriptor: PolyhedralBoundedSolidDescriptor = structuredClone(PolyhedralBoundedSolidTransfer.encode(solid));
    return PolyhedralBoundedSolidTransfer.decode(descriptor);
}

function hiddenLines(solid: PolyhedralBoundedSolid): number[] {
    const body = new SimpleBody();
    body.setGeometry(solid);
    body.setPosition(new Vector3Dd(0.1, -0.2, 0.05));
    const rotation: Matrix4x4d = new Matrix4x4d().axisRotation((25 * Math.PI) / 180, 0, 0, 1);
    body.setRotation(rotation);
    body.setRotationInverse(rotation.inverse());
    const camera = new Camera();
    camera.setPosition(new Vector3Dd(4.0, -2.4, 3.2));
    camera.setRotation(new Matrix4x4d().eulerAnglesRotation((149 * Math.PI) / 180, (-38 * Math.PI) / 180, 0.0));
    camera.updateVectors();
    const lines = [new Calligraphic2DBuffer(), new Calligraphic2DBuffer(), new Calligraphic2DBuffer()];
    HiddenLineRenderer.executeAppelAlgorithm(
        new ArrayList<SimpleBody>([body]),
        camera,
        lines[0]!,
        lines[1]!,
        lines[2]!,
    );
    const values: number[] = [];
    for (const buffer of lines) {
        values.push(buffer.getNumLines());
        for (let i = 0; i < buffer.getNumLines(); i++) {
            const [a, b] = buffer.get2DLine(i);
            values.push(a.x(), a.y(), b.x(), b.y());
        }
    }
    return values;
}

describe("PolyhedralBoundedSolidTransferTest", () => {
    const fixtures: [string, () => PolyhedralBoundedSolid][] = [
        ["MANT1986_1", () => SimpleTestGeometryLibrary.createTestObjectMANT1986_1()],
        ["APPE1967_1", () => SimpleTestGeometryLibrary.createTestObjectAPPE1967_1()],
        ["sphere 24x12", () => new Sphere(1.0).exportToPolyhedralBoundedSolid(24, 12)],
        ["empty solid", () => new PolyhedralBoundedSolid()],
    ];

    for (const [name, create] of fixtures) {
        it("given_" + name + "_when_roundTripped_then_itIsItsStructuralCopy", () => {
            // 1. Arrange
            const solid: PolyhedralBoundedSolid = create();

            // Action
            const rebuilt: PolyhedralBoundedSolid = roundTrip(solid);

            // Assert
            expect(structure(rebuilt)).toEqual(structure(PolyhedralBoundedSolidStructuralCopy.copy(solid)));
            expect(structure(rebuilt)).toEqual(structure(solid));
        });
    }

    it("given_roundTrippedSolid_when_renderingHiddenLines_then_linesAreTheOriginalOnes", () => {
        // 1. Arrange
        const solid: PolyhedralBoundedSolid = SimpleTestGeometryLibrary.createTestObjectMANT1986_1();

        // Action
        const rebuilt: number[] = hiddenLines(roundTrip(solid));

        // Assert
        expect(rebuilt).toEqual(hiddenLines(solid));
    });

    it("given_encodedSolid_when_aVertexMoves_then_descriptorsDiffer", () => {
        // 1. Arrange
        const solid: PolyhedralBoundedSolid = SimpleTestGeometryLibrary.createTestObjectAPPE1967_1();
        const before: PolyhedralBoundedSolidDescriptor = PolyhedralBoundedSolidTransfer.encode(solid);

        // Action
        const same: boolean = PolyhedralBoundedSolidTransfer.sameDescriptor(
            before,
            PolyhedralBoundedSolidTransfer.encode(solid),
        );
        const vertex = solid.getVerticesList().get(0)!;
        vertex.setPosition(
            new Vector3Dd(vertex.getPosition().x() + 1.0e-12, vertex.getPosition().y(), vertex.getPosition().z()),
        );
        const moved: boolean = PolyhedralBoundedSolidTransfer.sameDescriptor(
            before,
            PolyhedralBoundedSolidTransfer.encode(solid),
        );

        // Assert
        expect(same).toBe(true);
        expect(moved).toBe(false);
    });

    it("given_inconsistentDescriptor_when_decoding_then_itIsRejected", () => {
        // 1. Arrange
        const descriptor = PolyhedralBoundedSolidTransfer.encode(
            SimpleTestGeometryLibrary.createTestObjectMANT1986_1(),
        );
        const broken = { ...descriptor, halfEdgeVertices: descriptor.halfEdgeVertices.slice(1) };
        const otherVersion = { ...descriptor, version: PolyhedralBoundedSolidTransfer.VERSION + 1 };

        // Action and assert
        expect(() => PolyhedralBoundedSolidTransfer.decode(broken)).toThrow(/Inconsistent/);
        expect(() => PolyhedralBoundedSolidTransfer.decode(otherVersion)).toThrow(/version/);
    });
});
