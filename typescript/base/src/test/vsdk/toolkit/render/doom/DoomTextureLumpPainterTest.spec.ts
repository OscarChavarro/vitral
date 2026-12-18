// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomTextureLumpPainterTest.java
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../GTestAssertions.js";
import { DoomTextureLumpPainter } from "vsdk/toolkit/render/doom/DoomTextureLumpPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { DoomTextureLumpTestTextures } from "../../media/doom/DoomTextureLumpTestTextures.js";

/**
The tests of DoomTextureLumpPainter, with a measurer of 10 pixels per character.
*/
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string, _fontSize: number): number => 10 * text.length,
    getTextHeight: (fontSize: number): number => fontSize,
};

const hasLabel = (list: Gizmo2DDrawList, text: string): boolean => {
    for (const primitive of list.getPrimitivesInDrawingOrder()) {
        if (primitive.getText() === text) {
            return true;
        }
    }
    return false;
};

describe("DoomTextureLumpPainterTest", () => {
    it("TheLabelsTellTheNameTheKindTheSizesAndTheFrame", () => {
        // Action
        const flat = DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedFlat());
        const patch = DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedWallPatch());
        const animation = DoomTextureLumpPainter.getAnimationLabels(DoomTextureLumpTestTextures.animatedWallPatch(), 2);

        // Assert
        expectEq(4, flat.size());
        expectEq("NUKAGE2", flat.get(0));
        expectEq("Type: FLAT", flat.get(1));
        expectEq("4 x 4 pixels, 4096 bytes", flat.get(2));
        expectEq("Frame 2 of 3 of the animation NUKAGE", flat.get(3));
        expectEq(5, patch.size());
        expectEq("Type: WALL PATCH", patch.get(1));
        expectEq("Patch of the wall texture SLADRIP2", patch.get(4));
        expectEq("Animation SLADRIP: 3 frames of 8 tics", animation.get(0));
        expectEq("Frame 3: WALL57_4 of SLADRIP3", animation.get(1));
    });

    it("TheTextureIsAtItsOwnSizeInTheUpperRightCornerAndEnlargedAtItsLeft", () => {
        // Arrange: the widest label, "64 x 64 pixels, 4360 bytes", is 260 pixels wide
        const texture = DoomTextureLumpTestTextures.stillWallPatch(64, 64);

        // Action
        const mini = DoomTextureLumpPainter.calculateRectangle(
            texture,
            DoomTextureLumpPainter.MINI,
            0,
            1000,
            700,
            MEASURER,
        );
        const big = DoomTextureLumpPainter.calculateRectangle(
            texture,
            DoomTextureLumpPainter.BIG,
            0,
            1000,
            700,
            MEASURER,
        );
        const scale = DoomTextureLumpPainter.getScale(texture, 1000, 700, MEASURER);

        // Assert: under its three lines, at the right margin; the room at the left of the column is 668 x 626
        // pixels, from (24, 24), where 9 times fits
        expectEq(1000 - 24 - 64, mini[0]);
        expectEq(24 + 3 * 26, mini[1]);
        expectEq(1000 - 24, mini[2]);
        expectEq(24 + 3 * 26 + 64, mini[3]);
        expectEq(9, scale);
        expectEq(70, big[0]);
        expectEq(49, big[1]);
        expectEq(70 + 576, big[2]);
        expectEq(49 + 576, big[3]);
        expectEq("Scale 9:1", DoomTextureLumpPainter.getScaleLabel(scale));
    });

    it("TheAnimationPlaysUnderTheTextureAtItsOwnSize", () => {
        // Arrange
        const texture = DoomTextureLumpTestTextures.animatedFlat();
        const list = new Gizmo2DDrawList();

        // Action: at the tic 8 it shows NUKAGE3
        const animation = DoomTextureLumpPainter.calculateRectangle(
            texture,
            DoomTextureLumpPainter.ANIMATION,
            8,
            1000,
            700,
            MEASURER,
        );
        DoomTextureLumpPainter.paint(list, texture, 8, 1000, 700, MEASURER);

        // Assert: under the four lines and the picture of the texture, the gap and its two lines, at the right margin
        expectEq(1000 - 24 - 4, animation[0]);
        expectEq(24 + 4 * 26 + 4 + 24 + 2 * 26, animation[1]);
        expectEq(1000 - 24, animation[2]);
        expectEq(24 + 4 * 26 + 4 + 24 + 2 * 26 + 4, animation[3]);
        expectTrue(hasLabel(list, "Frame 3: NUKAGE3"));
    });
});
