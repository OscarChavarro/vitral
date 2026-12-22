// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainterTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomBspLineSegmentElevation } from "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.js";
import { RGBColorPalette } from "vsdk/toolkit/media/palette/RGBColorPalette.js";
import { DoomMapMedia } from "vsdk/toolkit/media/doom/DoomMapMedia.js";
import { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { DoomBspLineSegmentElevationPainter } from "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { splitLines } from "../../environment/geometry/doom/DoomBspLeafTestFixtures.js";

const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string) => 10 * text.length,
    getTextHeight: (fontSize: number) => fontSize,
};

/** Images without textures or flats: the walls of the room have none */
function media(): DoomMapMedia {
    const indexes = new ArrayList<number>();
    indexes.add(0);
    return new DoomMapMedia(
        new RGBColorPalette(),
        new ArrayList<string>(),
        new ArrayList<DoomPicture>(),
        new ArrayList<string>(),
        new ArrayList<DoomPicture>(),
        new DoomPicture(1, 1, 0, 0, indexes, indexes),
    );
}

function elevation(): DoomBspLineSegmentElevation {
    return new DoomBspLineSegmentElevation(splitLines(), media(), 0);
}

// The seg 0 of DoomBspLeafTestFixtures.splitLines, the right half of the top line of the room, over the wall of its
// side in a viewport of 1000 x 800 pixels: the side is 128 x 128 map units, 300 pixels wide (0.3 of the viewport), so a
// map unit is 300 / 128 pixels and the frame goes from 676 to 976 and from 56 to 356.
describe("DoomBspLineSegmentElevationPainterTest", () => {
    it("given_lineSegment_when_spanPlaced_then_itsPartOfTheFrameOfItsSide", () => {
        // Action
        const span = DoomBspLineSegmentElevationPainter.calculateSpanRectangle(elevation(), 1000, 800);

        // Assert
        expect(span[0]).toBeCloseTo(826.0, 6);
        expect(span[1]).toBeCloseTo(56.0, 6);
        expect(span[2]).toBeCloseTo(976.0, 6);
        expect(span[3]).toBeCloseTo(356.0, 6);
    });

    it("given_lineSegment_when_spanPainted_then_veilCutFrameAndName", () => {
        // Arrange
        const list = new Gizmo2DDrawList();

        // Action
        DoomBspLineSegmentElevationPainter.paintSpan(list, elevation(), 1000, 800, MEASURER);

        // Assert: the veil over the left half (the right one is the seg), the cut of the node, the four sides of the
        // frame and the name under it
        const primitives = list.getPrimitivesInDrawingOrder();
        expect(primitives.length).toBe(7);
        expect(primitives[0]!.getKind()).toBe(Gizmo2DDrawList.Kind.POLYGON);
        expect(primitives[0]!.getX(0)).toBeCloseTo(676.0, 6);
        expect(primitives[0]!.getX(1)).toBeCloseTo(826.0, 6);
        expect(primitives[0]!.getOpacity()).toBeCloseTo(DoomBspLineSegmentElevationPainter.VEIL_OPACITY, 6);
        expect(primitives[1]!.getKind()).toBe(Gizmo2DDrawList.Kind.LINE);
        expect(primitives[1]!.getX(0)).toBeCloseTo(826.0, 6);
        expect(primitives[1]!.getColor().getR()).toBeCloseTo(0.0, 6);
        expect(primitives[2]!.getColor().getR()).toBeCloseTo(1.0, 6);
        expect(primitives[6]!.getText()).toBe("seg[0]  offset 64, length 64");
        expect(primitives[6]!.getY(0)).toBeCloseTo(356.0 + 8.0 + 10.0, 6);
    });
});
