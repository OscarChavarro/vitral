import { describe, expect, it } from "vitest";
import { ConvexWindowPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ConvexWindowPolygonClipper.js";
import { HomogeneousHalfSpace } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/HomogeneousHalfSpace.js";
import { PolygonVertex } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/PolygonVertex.js";
import { Random } from "java/util/Random.js";
import { ScreenPolygon } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/convexPolygonClipper/ScreenPolygon.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";

/** The window [-1, 1] x [-1, 1], in homogeneous coordinates. */
const WINDOW = [
    new HomogeneousHalfSpace(-1, 0, 0, -1),
    new HomogeneousHalfSpace(1, 0, 0, -1),
    new HomogeneousHalfSpace(0, -1, 0, -1),
    new HomogeneousHalfSpace(0, 1, 0, -1),
];

const MASK =
    ScreenPolygon.attributeBit(PolygonVertex.SX) |
    ScreenPolygon.attributeBit(PolygonVertex.SY) |
    ScreenPolygon.attributeBit(PolygonVertex.SW) |
    ScreenPolygon.attributeBit(PolygonVertex.U);

/** Regular polygon; the attribute u is a linear function, and v is not in the mask. */
function buildPolygon(n: number, cx: number, cy: number, radius: number, phase: number): ScreenPolygon {
    const v = [];
    for (let i = 0; i < n; i++) {
        const angle = phase + (2 * Math.PI * i) / n;
        const x = cx + radius * Math.cos(angle);
        const y = cy + radius * Math.sin(angle);
        v[i] = new PolygonVertex(x, y, 0, 1, 0, 0, 0, 3 * x - 2 * y + 1, 7, 0, 0, 0);
    }
    return new ScreenPolygon(n, MASK, v);
}

function areaOf(p: ScreenPolygon): number {
    let area = 0;
    for (let i = 0; i < p.getNumberOfVertices(); i++) {
        const a = p.getVertex(i);
        const b = p.getVertex((i + 1) % p.getNumberOfVertices());
        area += (a.getSx() * b.getSy() - b.getSx() * a.getSy()) / 2;
    }
    return area;
}

describe("ConvexWindowPolygonClipperTest", () => {
    it.each([3, 4, 5, 6])(
        "given_randomPolygons_when_clippedByAPlaneAndItsOpposite_then_thePartsCompleteThem %s",
        (n: number) => {
            const random = new Random(n);
            for (let k = 0; k < 300; k++) {
                // 1. Arrange
                const polygon = buildPolygon(
                    n,
                    random.nextDouble() - 0.5,
                    random.nextDouble() - 0.5,
                    1,
                    random.nextDouble(),
                );
                const a = random.nextDouble() - 0.5;
                const b = random.nextDouble() - 0.5;
                const d = 0.6 * random.nextDouble() - 0.3;

                // Action
                const inside = ConvexWindowPolygonClipper.clipToHalfSpace(
                    polygon,
                    new HomogeneousHalfSpace(a, b, 0, d),
                );
                const outside = ConvexWindowPolygonClipper.clipToHalfSpace(
                    polygon,
                    new HomogeneousHalfSpace(-a, -b, 0, -d),
                );

                // Assert
                expect(Math.abs(areaOf(inside) + areaOf(outside) - areaOf(polygon))).toBeLessThanOrEqual(1e-9);
                expect(inside.getMask()).toBe(MASK);
                for (let i = 0; i < inside.getNumberOfVertices(); i++) {
                    const v = inside.getVertex(i);
                    expect(a * v.getSx() + b * v.getSy() + d).toBeLessThan(1e-12);
                    expect(Math.abs(v.getU() - (3 * v.getSx() - 2 * v.getSy() + 1))).toBeLessThanOrEqual(1e-9);
                    expect([0.0, 7.0]).toContain(v.getV());
                }
            }
        },
    );

    it("given_aPolygonAroundTheWindow_when_clipped_then_theWindowIsLeft", () => {
        // 1. Arrange
        const polygon = buildPolygon(6, 0, 0, 5, 0.1);

        // Action
        const clipped = ConvexWindowPolygonClipper.clipToHalfSpaces(polygon, WINDOW, 4);

        // Assert
        expect(clipped.getNumberOfVertices()).toBe(4);
        expect(Math.abs(areaOf(clipped) - 4)).toBeLessThanOrEqual(1e-9);
    });

    it("given_aPolygonInsideOrOutside_when_clipped_then_itIsTheSameOrEmpty", () => {
        // 1. Arrange
        const inside = buildPolygon(5, 0.1, 0.1, 0.5, 0);
        const outside = buildPolygon(5, 3, 3, 0.5, 0);

        // Action
        const same = ConvexWindowPolygonClipper.clipToHalfSpaces(inside, WINDOW, 4);
        const empty = ConvexWindowPolygonClipper.clipToHalfSpaces(outside, WINDOW, 4);

        // Assert
        expect(same.getNumberOfVertices()).toBe(5);
        for (let i = 0; i < 5; i++) {
            expect(same.getVertex(i)).toBe(inside.getVertex(i));
        }
        expect(empty.getNumberOfVertices()).toBe(0);
        expect(empty.getMask()).toBe(MASK);
    });

    /** A segment from the front to the back of the observer, where sw is negative. */
    it("given_aVertexBehindTheObserver_when_clippedByTheNearPlane_then_itIsCutInHomogeneousSpace", () => {
        // 1. Arrange
        const mask = MASK | ScreenPolygon.attributeBit(PolygonVertex.SZ);
        const triangle = new ScreenPolygon(3, mask, [
            new PolygonVertex(0, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
            new PolygonVertex(1, 0, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0),
            new PolygonVertex(0, 2, -1, -1, 0, 0, 0, 4, 0, 0, 0, 0),
        ]);

        // Action
        const clipped = ConvexWindowPolygonClipper.clipToHalfSpace(triangle, new HomogeneousHalfSpace(0, 0, 0, -1));

        // Assert
        expect(clipped.getNumberOfVertices()).toBe(4);
        for (let i = 0; i < 4; i++) {
            expect(clipped.getVertex(i).getSw()).toBeGreaterThanOrEqual(0);
            expect(clipped.getVertex(i).getSz()).toBe(clipped.getVertex(i).getSw());
        }
        expect(Math.abs(clipped.getVertex(0).getU() - 3)).toBeLessThanOrEqual(1e-12);
        expect(Math.abs(clipped.getVertex(0).getSy() - 1.5)).toBeLessThanOrEqual(1e-12);
    });

    it("given_theMaximumOfVertices_when_aPlaneAddsOne_then_itIsAFatalError", () => {
        // 1. Arrange
        const full = buildPolygon(ScreenPolygon.MAXIMUM_SIDES_PER_POLYGON, 0, 0, 1, 0.1);

        // Action and Assert
        expect(() =>
            ConvexWindowPolygonClipper.clipToHalfSpace(full, new HomogeneousHalfSpace(1, 0, 0, -0.99)),
        ).toThrow(VSDKFatalException);
        expect(() =>
            ConvexWindowPolygonClipper.clipToHalfSpace(full, new HomogeneousHalfSpace(1, 0, 0, -0.99)),
        ).toThrow("too many vertices");
    });

    it("given_aWrongNumberOfVertices_when_thePolygonIsBuilt_then_itIsAFatalError", () => {
        // 1. Arrange
        const tooMany = ScreenPolygon.MAXIMUM_SIDES_PER_POLYGON + 1;

        // Action and Assert
        expect(
            () =>
                new ScreenPolygon(
                    tooMany,
                    0,
                    Array.from({ length: tooMany }, () => new PolygonVertex()),
                ),
        ).toThrow(VSDKFatalException);
        expect(() => new ScreenPolygon(-1, 0, [])).toThrow(VSDKFatalException);
    });

    it("given_attributesInOrder_when_read_then_eachOneHasItsIndex", () => {
        // 1. Arrange
        const values = new Array<number>(PolygonVertex.NUMBER_OF_ATTRIBUTES).fill(0);
        for (let i = 0; i < values.length; i++) {
            values[i] = i + 1;
        }

        // Action
        const v = PolygonVertex.fromAttributes(values);

        // Assert
        expect([
            v.getSx(),
            v.getSy(),
            v.getSz(),
            v.getSw(),
            v.getX(),
            v.getY(),
            v.getZ(),
            v.getU(),
            v.getV(),
            v.getR(),
            v.getG(),
            v.getB(),
        ]).toEqual(values);
        for (let i = 0; i < values.length; i++) {
            expect(v.getCoord(i)).toBe(values[i]);
        }
        expect(v.getCoord(-1)).toBe(0);
        expect(v.getCoord(values.length)).toBe(0);
    });

    it("given_emptyValues_when_built_then_everythingIsZero", () => {
        // Action
        const polygon = new ScreenPolygon();
        const clipped = ConvexWindowPolygonClipper.clipToHalfSpace(polygon, new HomogeneousHalfSpace());

        // Assert
        expect(polygon.getNumberOfVertices()).toBe(0);
        expect(polygon.getMask()).toBe(0);
        expect(polygon.getVertex(0).getSw()).toBe(0);
        expect(clipped.getNumberOfVertices()).toBe(0);
    });
});
