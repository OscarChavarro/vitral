import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { ReentrantPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ReentrantPolygonClipper.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

/**
The clipping of a convex polygon in space by a plane, with and without tolerance.
*/
function square(): ArrayList<Vector3Dd> {
    const polygon = new ArrayList<Vector3Dd>();
    polygon.add(new Vector3Dd(0, 0, 0));
    polygon.add(new Vector3Dd(2, 0, 0));
    polygon.add(new Vector3Dd(2, 2, 0));
    polygon.add(new Vector3Dd(0, 2, 0));
    return polygon;
}

function needle(): ArrayList<Vector3Dd> {
    const polygon = new ArrayList<Vector3Dd>();
    polygon.add(new Vector3Dd(0, 0, 0));
    polygon.add(new Vector3Dd(2, 0, 0));
    polygon.add(new Vector3Dd(1, 0.0005, 0));
    return polygon;
}

function areaOf(polygon: ArrayList<Vector3Dd>): number {
    let doubleArea = new Vector3Dd();
    for (let i = 1; i + 1 < polygon.size(); i++) {
        doubleArea = doubleArea.add(
            polygon
                .get(i)
                .subtract(polygon.get(0))
                .crossProduct(polygon.get(i + 1).subtract(polygon.get(0))),
        );
    }
    return doubleArea.length() / 2;
}

describe("ReentrantPolygonClipperTest", () => {
    it("aPlaneThatCrossesTheSquareCutsIt", () => {
        // Arrange: A square of side 2 over z = 0, and the half-space x <= 0.5
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 0.5, 1e-6);

        // Assert
        expect(part.size()).toBe(4);
        expect(areaOf(part)).toBeCloseTo(1.0, 9);
    });

    it("aPlaneAcrossACornerAddsACorner", () => {
        // Arrange: The half-space x + y <= 3 takes a triangle of legs 1
        const component = Math.sqrt(0.5);

        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(
            square(),
            new Vector3Dd(component, component, 0),
            3 * component,
            1e-6,
        );

        // Assert
        expect(part.size()).toBe(5);
        expect(areaOf(part)).toBeCloseTo(3.5, 9);
    });

    it("aPlaneThatOnlyTouchesTheSquareDoesNotCutIt", () => {
        // Arrange: x <= 2 has one side of the square on its border
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 2.0, 1e-6);

        // Assert
        expect(part.size()).toBe(4);
        expect(areaOf(part)).toBeCloseTo(4.0, 9);
    });

    it("aSideNearerThanTheToleranceIsOnThePlane", () => {
        // Arrange: x <= 1.9999, with a tolerance of 0.001
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 1.9999, 0.001);

        // Assert
        expect(part.size()).toBe(4);
        expect(areaOf(part)).toBeCloseTo(4.0, 9);
    });

    it("aSquareOutOfTheHalfSpaceIsEmpty", () => {
        // Arrange: x <= -1
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), -1.0, 1e-6);

        // Assert
        expect(part.size()).toBe(0);
        expect(areaOf(part)).toBeCloseTo(0.0, 9);
    });

    it("aSquareThatOnlyTouchesTheHalfSpaceIsEmpty", () => {
        // Arrange: x <= 0 leaves one side of the square, without area
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(square(), new Vector3Dd(1, 0, 0), 0.0, 1e-6);

        // Assert
        expect(part.size()).toBe(0);
        expect(areaOf(part)).toBeCloseTo(0.0, 9);
    });

    it("aPartThinnerThanTheToleranceIsEmpty", () => {
        // Arrange: A long triangle whose height is less than the tolerance
        // Act
        const part = ReentrantPolygonClipper.clipToHalfSpace(needle(), new Vector3Dd(1, 0, 0), 10.0, 0.001);

        // Assert
        expect(part.size()).toBe(0);
        expect(areaOf(part)).toBeCloseTo(0.0, 9);
    });

    it("clipByPlaneKeepsThePartAboveTheDistance", () => {
        // Arrange: a vertical square of side 2 and the plane z = 0, 0.5 above it
        const polygon = [
            new Vector3Dd(0, 5, -1),
            new Vector3Dd(2, 5, -1),
            new Vector3Dd(2, 5, 1),
            new Vector3Dd(0, 5, 1),
        ];
        const clipped = [new Vector3Dd(9, 9, 9)];

        // Act
        ReentrantPolygonClipper.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.5, clipped);

        // Assert: a rectangle of 2 x 0.5
        expect(clipped.length).toBe(4);
        for (const corner of clipped) {
            expect(corner.z()).toBeGreaterThanOrEqual(0.5 - 1.0e-12);
            expect(corner.y()).toBeCloseTo(5.0, 12);
        }
        const side1 = clipped[1]!.subtract(clipped[0]!);
        const side2 = clipped[2]!.subtract(clipped[1]!);
        expect(side1.crossProduct(side2).length()).toBeCloseTo(1.0, 12);
    });

    it("clipByPlaneOfAPolygonBehindIsEmpty", () => {
        // Arrange
        const polygon = [new Vector3Dd(0, 0, -1), new Vector3Dd(1, 0, -1), new Vector3Dd(0, 1, -2)];
        const clipped: Vector3Dd[] = [];

        // Act
        ReentrantPolygonClipper.clipByPlane(polygon, new Vector3Dd(0, 0, 1), 0.0, 0.0, clipped);

        // Assert
        expect(clipped.length).toBe(0);
    });
});
