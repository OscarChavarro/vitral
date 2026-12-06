// Port of java/base/src/test/vsdk/toolkit/fixtures/SimpleCorridorSampleTest.java
import { describe, expect, it } from "vitest";
import { SimpleCorridorSample } from "vsdk/toolkit/fixtures/SimpleCorridorSample.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the geometry of the sample corridor scene.
*/
describe("SimpleCorridorSampleTest", () => {
    it("given_defaultCorridor_when_painted_then_tilesInColorGroups", () => {
        // 1. Arrange
        const corridor = new SimpleCorridorSample();
        const list = new Gizmo3DDrawList();

        // Action
        corridor.paint(list);

        // Assert
        // Floor and ceiling (room and 4 corridors each), 4 end walls and 2
        // side walls per corridor
        expect(list.getPrimitives()).toHaveLength(5 + 5 + 4 + 8);
        let quads = 0;
        for (const p of list.getPrimitives()) {
            expect(p.getKind()).toBe(Gizmo3DDrawList.Kind.TRIANGLES);
            expect(p.isTranslucent()).toBe(false);
            quads += p.getNumberOfVertices() / 6;
        }
        expect(quads).toBe(2 * (6 * 6 + 4 * 20 * 6) + 4 * 4 * 6 + 4 * (4 * 20 + 20 * 4));
        expect(list.getPrimitives()[0]!.getColor(0).equals(SimpleCorridorSample.FLOOR_COLOR)).toBe(true);
        expect(list.getPrimitives()[5]!.getColor(0).equals(SimpleCorridorSample.CEILING_COLOR)).toBe(true);
        expect(list.getPrimitives()[12]!.getColor(0).equals(SimpleCorridorSample.END_WALL_COLORS[2]!)).toBe(true);
        expect(list.getPrimitives()[21]!.getColor(0).equals(SimpleCorridorSample.SIDE_WALL_COLOR)).toBe(true);
    });

    it("given_defaultCorridor_when_painted_then_floorTilesAreUnderTheFloorAndFaceUp", () => {
        // 1. Arrange
        const corridor = new SimpleCorridorSample();
        const list = new Gizmo3DDrawList();

        // Action
        corridor.paint(list);

        // Assert
        const room = list.getPrimitives()[0]!;
        const a = room.getVertex(0);
        const b = room.getVertex(1);
        const c = room.getVertex(2);
        expectNear(a.x(), -3 + 0.025);
        expectNear(a.y(), -3 + 0.025);
        expectNear(a.z(), -SimpleCorridorSample.ROOM_FLOOR_OFFSET);
        expect(b.subtract(a).crossProduct(c.subtract(a)).z()).toBeGreaterThan(0);
        // The ceiling faces down, at the height of the corridor
        const ceiling = list.getPrimitives()[5]!;
        const d = ceiling.getVertex(0);
        const e = ceiling.getVertex(1);
        const f = ceiling.getVertex(2);
        expectNear(d.z(), corridor.getHeight() + SimpleCorridorSample.ROOM_FLOOR_OFFSET);
        expect(e.subtract(d).crossProduct(f.subtract(d)).z()).toBeLessThan(0);
    });
});
