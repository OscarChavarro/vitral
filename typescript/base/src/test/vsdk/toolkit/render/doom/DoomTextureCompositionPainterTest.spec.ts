// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomTextureCompositionPainterTest.java
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomPatchPlacement } from "vsdk/toolkit/media/doom/DoomPatchPlacement.js";
import { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { DoomTextureComposition } from "vsdk/toolkit/media/doom/DoomTextureComposition.js";
import { DoomTextureDefinition } from "vsdk/toolkit/media/doom/DoomTextureDefinition.js";
import { DoomTextureCompositionLayout } from "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.js";
import { DoomTextureCompositionPainter } from "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.js";
import { Gizmo2DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.js";
import type { InputGizmo2DPainter } from "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.js";
import { DoomTextureLumpTestTextures } from "../../media/doom/DoomTextureLumpTestTextures.js";

/**
The tests of DoomTextureCompositionLayout and DoomTextureCompositionPainter, with a measurer of 10 pixels per
character.
*/
const MEASURER: InputGizmo2DPainter.TextMeasurer = {
    getTextWidth: (text: string, _fontSize: number): number => 10 * text.length,
    getTextHeight: (fontSize: number): number => fontSize,
};

describe("DoomTextureCompositionPainterTest", () => {
    /**
    DOOR, of 64 x 64, with a patch of 64 x 64 and another one of 32 x 32 that goes out of its left and bottom sides
    */
    const twoPatches = (): DoomTextureComposition => {
        const placements = new ArrayList<DoomPatchPlacement>();
        placements.add(new DoomPatchPlacement("WALL", 0, 0, 7));
        placements.add(new DoomPatchPlacement("SIGN", -8, 48, 9));
        const pictures = new ArrayList<DoomPicture>();
        pictures.add(DoomTextureLumpTestTextures.pictureOf(64, 64));
        pictures.add(DoomTextureLumpTestTextures.pictureOf(32, 32));
        const definition = new DoomTextureDefinition("DOOR", 64, 64, placements);
        return new DoomTextureComposition("TEXTURE1", 3, definition, pictures);
    };

    /**
    LITE, of 32 x 128, with a number of patches of 8 x 8
    */
    const manyPatches = (count: number): DoomTextureComposition => {
        const placements = new ArrayList<DoomPatchPlacement>();
        const pictures = new ArrayList<DoomPicture>();
        for (let p = 0; p < count; p++) {
            placements.add(new DoomPatchPlacement("LITE" + p, 8 * (p % 4), 8 * Math.trunc(p / 4), p));
            pictures.add(DoomTextureLumpTestTextures.pictureOf(8, 8));
        }
        const definition = new DoomTextureDefinition("LITE", 32, 128, placements);
        return new DoomTextureComposition("TEXTURE1", 0, definition, pictures);
    };

    const expectRectangle = (
        left: number,
        top: number,
        right: number,
        bottom: number,
        r: [number, number, number, number],
    ): void => {
        expectEq(left, r[0]);
        expectEq(top, r[1]);
        expectEq(right, r[2]);
        expectEq(bottom, r[3]);
    };

    const hasLabel = (list: Gizmo2DDrawList, text: string): boolean => {
        for (const primitive of list.getPrimitivesInDrawingOrder()) {
            if (primitive.getText() === text) {
                return true;
            }
        }
        return false;
    };

    it("TheLabelsTellTheTextureAndThePlaceOfEachPatch", () => {
        // Action
        const labels = DoomTextureCompositionPainter.getLabels(twoPatches());
        const patch = DoomTextureCompositionPainter.getPatchLabels(twoPatches(), 1);
        const tile = DoomTextureCompositionPainter.getTileLabels(twoPatches(), 1, true);
        const number = DoomTextureCompositionPainter.getTileLabels(twoPatches(), 1, false);

        // Assert
        expectEq("DOOR", labels.get(0));
        expectEq("64 x 64 pixels, 2 patches", labels.get(2));
        expectEq("TEXTURE1, texture[3]", labels.get(3));
        expectEq("patch[1]: SIGN", patch.get(0));
        expectEq("PNAMES[9] at (-8, 48)", patch.get(1));
        expectEq("32 x 32 pixels", patch.get(2));
        expectEq("1: SIGN", tile.get(0));
        expectEq("PNAMES[9] at (-8, 48)", tile.get(1));
        expectEq(1, number.size());
        expectEq("1", number.get(0));
    });

    it("ThePatchesAreTakenApartAndFramedInsideTheTexture", () => {
        // Action
        const layout = new DoomTextureCompositionLayout(twoPatches(), 1200, 700, MEASURER);
        const texture = layout.getTextureRectangle();
        const scale = layout.getTextureScale();
        const wall = layout.getPatchRectangle(0);
        const sign = layout.getPatchRectangle(1);

        // Assert: the pictures have whole factors, do not touch, and the frames are cut to the texture
        expectTrue(layout.isDetailed());
        expectTrue(layout.getPatchScale() >= 1.0 && layout.getPatchScale() <= scale);
        expectEq(64 * scale, texture[2] - texture[0]);
        expectEq(64 * layout.getPatchScale(), wall[2] - wall[0]);
        expectEq(32 * layout.getPatchScale(), sign[3] - sign[1]);
        expectTrue(wall[0] >= texture[2] || wall[1] >= texture[3]);
        expectTrue(sign[0] >= wall[2] || sign[1] >= wall[3]);
        expectTrue(Math.max(wall[2], sign[2]) <= 1200 - 24 - layout.getColumnWidth());
        expectTrue(texture[0] >= 24 && texture[1] >= 24 && Math.max(wall[3], sign[3]) <= 700 - 24);
        expectRectangle(texture[0], texture[1], texture[2], texture[3], layout.getPatchFrame(0)!);
        expectRectangle(
            texture[0],
            texture[1] + 48 * scale,
            texture[0] + 24 * scale,
            texture[3],
            layout.getPatchFrame(1)!,
        );
    });

    it("ManyPatchesHaveOnlyTheirNumbersWhenTheirLinesDoNotFit", () => {
        // Arrange: in the small viewport the lines of the patches do not fit
        const composition = manyPatches(64);

        // Action
        const large = new DoomTextureCompositionLayout(composition, 3000, 1400, MEASURER);
        const small = new DoomTextureCompositionLayout(composition, 900, 700, MEASURER);

        // Assert
        expectTrue(large.isDetailed());
        expectTrue(!small.isDetailed());
        for (let p = 0; p < 64; p++) {
            const tile = small.getPatchRectangle(p);
            expectTrue(tile[2] <= 900 - 24 - small.getColumnWidth() && tile[3] <= 700 - 24);
        }
    });

    it("TheSelectedPatchHasItsLinesInTheColumnAndAMissingOneSaysSo", () => {
        // Arrange
        const placements = new ArrayList<DoomPatchPlacement>();
        placements.add(new DoomPatchPlacement("GONE", 0, 0, 2));
        const pictures = new ArrayList<DoomPicture>();
        pictures.add(new DoomPicture());
        const definition = new DoomTextureDefinition("LOST", 64, 64, placements);
        const gone = new DoomTextureComposition("TEXTURE2", 0, definition, pictures);
        const layout = new DoomTextureCompositionLayout(gone, 1200, 700, MEASURER);
        const selected = new Gizmo2DDrawList();
        const whole = new Gizmo2DDrawList();

        // Action
        DoomTextureCompositionPainter.paint(selected, gone, layout, 0, 1200, MEASURER);
        DoomTextureCompositionPainter.paint(whole, gone, layout, -1, 1200, MEASURER);

        // Assert
        expectTrue(layout.getPatchFrame(0) === null);
        expectTrue(hasLabel(selected, "patch[0]: GONE"));
        expectTrue(hasLabel(selected, "not in the WAD"));
        expectTrue(!hasLabel(whole, "patch[0]: GONE"));
        expectTrue(hasLabel(whole, "0: GONE"));
        expectTrue(hasLabel(whole, "64 x 64 pixels, 1 patch"));
    });
});
