// Port of java/base/src/test/vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainterTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { PolyhedralBoundedSolidDebugPainter } from "vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;
const P = PolyhedralBoundedSolidDebugPainter;

function createCube(): PolyhedralBoundedSolid {
    return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
}

function createCamera(): Camera {
    const camera = new Camera();

    camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(new Vector3Dd(5, 3, 2));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

function findVisibleEdge(solid: PolyhedralBoundedSolid, camera: Camera): number {
    for (let i = 0; i < solid.getEdgesList().size(); i++) {
        const seen = new Gizmo3DDrawList();
        P.paintEdgeVisibility(seen, solid, camera, i);
        if (!seen.getPrimitives()[0]!.getColor(0).equals(P.HIDDEN_EDGE_COLOR)) {
            return i;
        }
    }
    return -1;
}

/**
Exercises the debug presentations of a solid, on a unit cube (12 edges,
8 vertices, 6 faces of 4 half edges).
*/
describe("PolyhedralBoundedSolidDebugPainterTest", () => {
    it("given_cube_when_edgesPainted_then_twelveThinWhiteSegments", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintEdges(list, solid);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const edges = list.getPrimitives()[0]!;
        expect(edges.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(edges.getNumberOfVertices()).toBe(12 * 2);
        expect(edges.getLineWidth()).toBe(P.EDGE_LINE_WIDTH);
        expect(edges.getDepthBias()).toBe(P.WIREFRAME_DEPTH_BIAS);
        expect(edges.getColor(0).equals(new ColorRgb(1, 1, 1))).toBe(true);
    });

    it("given_markedEdge_when_edgesPainted_then_itIsWider", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        solid
            .getEdgesList()
            .get(0)!
            .setDebugColor(new ColorRgb(0, 1, 0));

        // Action
        P.paintEdges(list, solid);

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        expect(list.getPrimitives()[0]!.getLineWidth()).toBe(P.MARKED_EDGE_LINE_WIDTH);
        expect(list.getPrimitives()[0]!.getNumberOfVertices()).toBe(2);
        expect(list.getPrimitives()[1]!.getNumberOfVertices()).toBe(11 * 2);
    });

    it("given_cube_when_verticesPainted_then_eightRedPoints", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintVertices(list, solid);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const points = list.getPrimitives()[0]!;
        expect(points.getKind()).toBe(Gizmo3DDrawList.Kind.POINTS);
        expect(points.getNumberOfVertices()).toBe(8);
        expect(points.getPointSize()).toBe(P.VERTEX_POINT_SIZE);
        expect(points.getDepthBias()).toBe(P.POINTS_DEPTH_BIAS);
    });

    it("given_cube_when_vertexNormalsPainted_then_oneSegmentPerHalfEdgeAlongTheFaceNormal", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintVertexNormals(list, solid);

        // Assert
        const normals = list.getPrimitives()[0]!;
        expect(normals.getNumberOfVertices()).toBe(6 * 4 * 2);
        expect(normals.getColor(0).equals(P.NORMAL_COLOR)).toBe(true);
        const length = normals.getVertex(1).subtract(normals.getVertex(0)).length();
        expect(Math.abs(length - P.NORMAL_LINE_LENGTH * 0.99)).toBeLessThanOrEqual(EPS);
    });

    it("given_validCube_when_degenerateFacesPainted_then_nothingIsAdded", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintDegenerateFaces(list, solid);

        // Assert
        expect(list.getPrimitives()).toHaveLength(0);
        expect(P.isDrawnAsBoundaryOnly(solid.getPolygonsList().get(0)!)).toBe(false);
    });

    it("given_oneFace_when_faceBoundariesPainted_then_curvedArrowsInItsColor", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintFaceBoundaries(list, solid, 2);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const arrows = list.getPrimitives()[0]!;
        expect(arrows.getLineWidth()).toBe(P.SELECTED_FACE_LINE_WIDTH);
        expect(arrows.getColor(0).equals(P.colorForFaceIndex(2))).toBe(true);
        // Each of the 4 half edges is a curved arrow of several segments
        expect(arrows.getNumberOfVertices()).toBeGreaterThan(4 * 2);
    });

    it("given_allFaces_when_faceBoundariesPainted_then_eachFaceHasItsColor", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintFaceBoundaries(list, solid, -1);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const arrows = list.getPrimitives()[0]!;
        expect(arrows.getLineWidth()).toBe(P.FACE_LINE_WIDTH);
        expect(arrows.getColor(0).equals(P.colorForFaceIndex(0))).toBe(true);
        expect(arrows.getColor(arrows.getNumberOfVertices() - 1).equals(P.colorForFaceIndex(5))).toBe(true);
    });

    it("given_noCamera_when_edgeVisibilityPainted_then_allEdgesAreVisible", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();

        // Action
        P.paintEdgeVisibility(list, solid, null, -1);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const edges = list.getPrimitives()[0]!;
        expect(edges.getNumberOfVertices()).toBe(12 * 2);
        expect(edges.getColor(0).equals(P.VISIBLE_EDGE_COLOR)).toBe(true);
    });

    it("given_camera_when_edgeVisibilityPainted_then_edgesAreHiddenContourOrVisible", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();
        let hidden = 0;
        let contour = 0;
        let visible = 0;

        // Action
        P.paintEdgeVisibility(list, solid, createCamera(), -1);

        // Assert
        for (const p of list.getPrimitives()) {
            for (let i = 0; i < p.getNumberOfVertices(); i += 2) {
                const c = p.getColor(i);
                if (c.equals(P.HIDDEN_EDGE_COLOR)) {
                    hidden++;
                } else if (c.equals(P.CONTOUR_EDGE_COLOR)) {
                    contour++;
                } else {
                    visible++;
                }
            }
        }
        // Seen from the side of a corner: 3 faces in front, 3 behind
        expect(hidden + contour + visible).toBe(12);
        expect(hidden).toBe(3);
        expect(contour).toBe(6);
        expect(visible).toBe(3);
    });

    it("given_oneEdgeAndCamera_when_edgeVisibilityPainted_then_faceNormalsAndSamplesAreAdded", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();
        const camera = createCamera();
        const edge = findVisibleEdge(solid, camera);

        // Action
        P.paintEdgeVisibility(list, solid, camera, edge);

        // Assert
        let segments = 0;
        let samples = 0;
        for (const p of list.getPrimitives()) {
            if (p.getKind() === Gizmo3DDrawList.Kind.LINES) {
                segments += p.getNumberOfVertices() / 2;
            } else {
                samples += p.getNumberOfVertices();
            }
        }
        // The edge and the normals of its two faces
        expect(segments).toBe(3);
        expect(samples).toBe(P.EDGE_SAMPLES);
    });

    it("given_configurationWithEverything_when_painted_then_overlaysInOrder", () => {
        // 1. Arrange
        const solid = createCube();
        const list = new Gizmo3DDrawList();
        const quality = new RendererConfiguration();

        quality.setWires(true);
        quality.setPoints(true);
        quality.setNormals(true);
        quality.setBoundingVolume(true);
        quality.setSelectionCorners(true);

        // Action
        P.paint(list, solid, quality);

        // Assert
        // Edges, vertices, normals, then the box and the corners share the
        // width and bias of the normals
        expect(list.getPrimitives()).toHaveLength(3);
        expect(list.getPrimitives()[0]!.getDepthBias()).toBe(P.WIREFRAME_DEPTH_BIAS);
        expect(list.getPrimitives()[1]!.getKind()).toBe(Gizmo3DDrawList.Kind.POINTS);
        const marks = list.getPrimitives()[2]!;
        expect(marks.getNumberOfVertices()).toBe(6 * 4 * 2 + 12 * 2 + 8 * 3 * 2);
        expect(marks.getColor(6 * 4 * 2).equals(quality.getBoundingVolumeColor())).toBe(true);
    });
});
