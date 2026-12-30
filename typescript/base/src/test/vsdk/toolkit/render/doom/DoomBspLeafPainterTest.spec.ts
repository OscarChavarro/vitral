// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomBspLeafPainterTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { DoomBspLeafBoundary } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.js";
import { DoomBspLeafPolygons } from "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.js";
import { DoomBspTree } from "vsdk/toolkit/environment/geometry/doom/DoomBspTree.js";
import type { DoomMap } from "vsdk/toolkit/environment/geometry/doom/DoomMap.js";
import { DoomViewerPlanView } from "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.js";
import { DoomBspLeafPainter } from "vsdk/toolkit/render/doom/DoomBspLeafPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";
import { splitRoom } from "../../environment/geometry/doom/DoomBspLeafTestFixtures.js";

// The leaf 0 of splitRoom, the right half of the room, with its three walls and the opening of the node 0 on x = 64,
// at the height 128, seen in a plan view of 400 x 200 pixels that frames the room.

function planCamera(): Camera {
    const camera = new Camera();
    camera.updateViewportResize(400, 200);
    DoomViewerPlanView.frame(camera, new Vector3Dd(0, 0, 0), new Vector3Dd(128, 128, 128));
    camera.updateVectors();
    return camera;
}

function boundaryOf(map: DoomMap, leaf: number): DoomBspLeafBoundary {
    return new DoomBspLeafBoundary(
        map,
        new DoomBspTree(map.getNodes()),
        new DoomBspLeafPolygons(map).getPolygon(leaf),
        leaf,
    );
}

function expectColor(primitive: Gizmo3DDrawList.Primitive, r: number, g: number, b: number): void {
    const color = primitive.getColor(0);
    expect(color.getR()).toBeCloseTo(r, 6);
    expect(color.getG()).toBeCloseTo(g, 6);
    expect(color.getB()).toBeCloseTo(b, 6);
}

function textsOf(list: Gizmo2DDrawList): (string | null)[] {
    return list.getPrimitivesInDrawingOrder().map((primitive) => primitive.getText());
}

describe("DoomBspLeafPainterTest", () => {
    it("given_leafAlone_when_painted_then_dashedOpeningThenWallsWithMarks", () => {
        // Arrange
        const map = splitRoom();
        const list = new Gizmo3DDrawList();

        // Action
        DoomBspLeafPainter.paintLeaf(list, map, boundaryOf(map, 0), 128.0, planCamera(), true);

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        const openings = list.getPrimitives()[0]!;
        const walls = list.getPrimitives()[1]!;
        expect(openings.getNumberOfVertices() % 6).toBe(0);
        expect(openings.getNumberOfVertices()).toBeGreaterThan(6);
        expect(walls.getNumberOfVertices()).toBe(3 * 6 + 3 * 6);
        expectColor(openings, 0.0, 1.0, 1.0);
        expectColor(walls, 1.0, 1.0, 0.0);
        expect(walls.getVertex(0).z()).toBeCloseTo(128.0, 6);
    });

    it("given_leafAmongOthers_when_painted_then_thinWallsWithoutMarks", () => {
        // Arrange
        const map = splitRoom();
        const list = new Gizmo3DDrawList();

        // Action
        DoomBspLeafPainter.paintLeaf(list, map, boundaryOf(map, 0), 128.0, planCamera(), false);

        // Assert
        expect(list.getPrimitives()).toHaveLength(2);
        expect(list.getPrimitives()[1]!.getNumberOfVertices()).toBe(3 * 6);
    });

    it("given_leafAlone_when_labeled_then_nameSegsAndNode", () => {
        // Arrange
        const map = splitRoom();
        const alone = new Gizmo2DDrawList();
        const among = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintLabels(alone, map, boundaryOf(map, 0), 128.0, planCamera(), true);
        DoomBspLeafPainter.paintLabels(among, map, boundaryOf(map, 0), 128.0, planCamera(), false);

        // Assert
        expect(textsOf(alone)).toEqual(["s0", "0", "1", "2", "node 0"]);
        expect(textsOf(among)).toEqual(["s0"]);
    });

    it("given_leaf_when_hudPainted_then_nameSegsAndOpenings", () => {
        // Arrange
        const map = splitRoom();
        const list = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintHud(list, map, boundaryOf(map, 0));

        // Assert
        expect(textsOf(list)).toEqual([
            "Sub sector s0, sector 0",
            "seg 0: vertex 4 to 3, lineDef 0, front",
            "seg 1: vertex 3 to 2, lineDef 1, front",
            "seg 2: vertex 2 to 1, lineDef 2, front",
            "opening: partition of node 0",
        ]);
        expect(list.getPrimitivesInDrawingOrder()[0]!.getColor().getR()).toBeCloseTo(1.0, 6);
        expect(list.getPrimitivesInDrawingOrder()[4]!.getColor().getR()).toBeCloseTo(0.0, 6);
    });

    it("given_selectedLineSegment_when_hudPainted_then_itsRowIsWhite", () => {
        // Arrange
        const map = splitRoom();
        const list = new Gizmo2DDrawList();

        // Action
        DoomBspLeafPainter.paintHud(list, map, boundaryOf(map, 1), 4);

        // Assert: the rows of the segs 3, 4 and 5, with the seg 4 in white
        const rows = list.getPrimitivesInDrawingOrder();
        expect(rows[2]!.getText()).toMatch(/^seg 4:/);
        expect(rows[1]!.getColor().getB()).toBeCloseTo(0.0, 6);
        expect(rows[2]!.getColor().getB()).toBeCloseTo(1.0, 6);
        expect(rows[3]!.getColor().getB()).toBeCloseTo(0.0, 6);
    });

    it("given_leaf_when_figureHeightAsked_then_floorOfItsSector", () => {
        // Arrange
        const map = splitRoom();

        // Action
        const height = DoomBspLeafPainter.getFigureHeight(map, 1);

        // Assert: the room has its floor at 0 and its ceiling at 128
        expect(height).toBeCloseTo(0.0, 6);
    });
});
