// Port of java/base/src/test/vsdk/toolkit/render/gizmo/Gizmo3DDrawListTest.java
import { describe, expect, it } from "vitest";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

/**
Exercises the list of world space primitives of the gizmos drawn with a
depth buffer.
*/
describe("Gizmo3DDrawListTest", () => {
    const RED = new ColorRgb(1, 0, 0);
    const GREEN = new ColorRgb(0, 1, 0);

    function triangle(): Vector3Dd[] {
        return [new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)];
    }

    it("given_opaqueAndTranslucentPrimitives_when_ordered_then_opaqueOnesGoFirst", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        list.addStrip(triangle(), RED, 0.5);
        list.addFanTriangles(triangle(), RED, 1.0);
        list.addTriangles(triangle(), GREEN, 0.25);
        list.addPolygon(triangle(), GREEN, 1.0);

        // Action
        const ordered = list.getPrimitivesInDrawingOrder();

        // Assert
        expect(list.hasTranslucentPrimitives()).toBe(true);
        expect(ordered.map((p) => p.getKind())).toEqual([
            Gizmo3DDrawList.Kind.TRIANGLE_FAN,
            Gizmo3DDrawList.Kind.TRIANGLE_FAN,
            Gizmo3DDrawList.Kind.TRIANGLE_STRIP,
            Gizmo3DDrawList.Kind.TRIANGLES,
        ]);
        expect(ordered[2]!.getOpacity()).toBe(0.5);
        expect(ordered[3]!.isTranslucent()).toBe(true);
    });

    it("given_degeneratePrimitives_when_added_then_areIgnored", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();
        const two = [new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)];

        // Action
        list.addPolygon(two, RED, 1.0);
        list.addStrip(two, RED, 1.0);
        list.addFanTriangles(two, RED, 1.0);
        list.addFanAsPolygon(two, RED, 1.0);
        list.addTriangles(two, RED, 1.0);

        // Assert
        expect(list.getPrimitives()).toHaveLength(0);
        expect(list.hasTranslucentPrimitives()).toBe(false);
    });

    it("given_consecutiveSegments_when_added_then_sameStyleOnesShareAPrimitive", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();
        const a = new Vector3Dd(0, 0, 0);
        const b = new Vector3Dd(1, 0, 0);

        // Action
        list.addSegment(a, b, RED, 2.0, -0.001);
        list.addSegment(b, a, GREEN, 2.0, -0.001);
        list.addSegment(a, b, RED, 3.0, -0.001);
        list.addTriangles(triangle(), RED, 1.0);
        list.addSegment(a, b, RED, 3.0, -0.001);

        // Assert
        const primitives = list.getPrimitives();
        expect(primitives).toHaveLength(4);
        const first = primitives[0]!;
        expect(first.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(first.getNumberOfVertices()).toBe(4);
        expect(first.getLineWidth()).toBe(2.0);
        expect(first.getDepthBias()).toBe(-0.001);
        expect(first.getColor(2).equals(GREEN)).toBe(true);
        expect(primitives[1]!.getNumberOfVertices()).toBe(2);
    });

    it("given_primitive_when_arraysBuilt_then_holdItsVerticesAndColors", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        list.addStrip(triangle(), GREEN, 0.5);
        const p = list.getPrimitives()[0]!;

        // Action
        const positions = p.buildPositions();
        const rgb = p.buildRgbColors();
        const rgba = p.buildRgbaColors();

        // Assert
        expect([...positions]).toEqual([0, 0, 0, 1, 0, 0, 0, 1, 0]);
        expect([...rgb]).toEqual([0, 1, 0, 0, 1, 0, 0, 1, 0]);
        expect([...rgba]).toEqual([0, 1, 0, 0.5, 0, 1, 0, 0.5, 0, 1, 0, 0.5]);
    });

    it("given_list_when_cleared_then_isEmpty", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        list.addTriangles(triangle(), RED, 1.0);

        // Action
        list.clear();

        // Assert
        expect(list.getPrimitives()).toHaveLength(0);
    });

    it("given_pointsOfTwoSizes_when_added_then_consecutiveEqualOnesShareAPrimitive", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();
        const a = new Vector3Dd(0, 0, 0);
        const b = new Vector3Dd(1, 0, 0);

        // Action
        list.addPoint(a, RED, 4.0, -0.001);
        list.addPoint(b, GREEN, 4.0, -0.001);
        list.addPoint(a, RED, 2.0, -0.001);
        list.addSegment(a, b, RED, 2.0, -0.001);
        list.addPoint(b, RED, 2.0, -0.001);

        // Assert
        const primitives = list.getPrimitives();
        expect(primitives).toHaveLength(4);
        const first = primitives[0]!;
        expect(first.getKind()).toBe(Gizmo3DDrawList.Kind.POINTS);
        expect(first.getNumberOfVertices()).toBe(2);
        expect(first.getPointSize()).toBe(4.0);
        expect(first.getDepthBias()).toBe(-0.001);
        expect(first.isTranslucent()).toBe(false);
        expect(first.getColor(1).equals(GREEN)).toBe(true);
        expect(primitives[1]!.getPointSize()).toBe(2.0);
        expect(primitives[2]!.getKind()).toBe(Gizmo3DDrawList.Kind.LINES);
        expect(primitives[3]!.getNumberOfVertices()).toBe(1);
    });
});
