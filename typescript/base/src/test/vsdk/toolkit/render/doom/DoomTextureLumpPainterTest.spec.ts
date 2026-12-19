// Port of java/base/src/test/vsdk/toolkit/render/doom/DoomTextureLumpPainterTest.java
import { describe, it } from "vitest";
import { expectEq, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { DoomPicture } from "vsdk/toolkit/media/doom/DoomPicture.js";
import { DoomTextureLump } from "vsdk/toolkit/media/doom/DoomTextureLump.js";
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

    it("TheLabelsOfASpriteTellItsFrameItsAngleAndItsOffsets", () => {
        // Arrange: the frame A of TROO, seen from the angle 2 and, mirrored, from the angle 8
        const names = new ArrayList<string>();
        names.add("TROOA2A8");
        const frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpTestTextures.pictureOf(40, 55, 17, 50));
        const mirrored = new ArrayList<boolean>();
        mirrored.add(false);
        const still = new DoomTextureLump(
            "TROOA2A8",
            DoomTextureLump.SPRITE,
            1564,
            "TROO",
            names,
            new ArrayList<string>(),
            frames,
            0,
            2,
            mirrored,
        );

        // Action
        const sprite = DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedSprite());
        const animation = DoomTextureLumpPainter.getAnimationLabels(DoomTextureLumpTestTextures.animatedSprite(), 0);
        const stillLabels = DoomTextureLumpPainter.getLabels(still);

        // Assert
        expectEq(6, sprite.size());
        expectEq("SARGE8", sprite.get(0));
        expectEq("Type: SPRITE", sprite.get(1));
        expectEq("2 x 3 pixels, 500 bytes", sprite.get(2));
        expectEq("Sprite SARG, frame E, angle 8", sprite.get(3));
        expectEq("Offsets: left 1, top 3", sprite.get(4));
        expectEq("Frame 2 of 2 of SARG from the angle 8", sprite.get(5));
        expectEq("Sprite SARG from the angle 8: 2 frames of 8 tics", animation.get(0));
        expectEq("Frame A: SARGA2A8 mirrored", animation.get(1));
        expectEq(5, stillLabels.size());
        expectEq("Sprite TROO, frame A, angle 2 and angle 8 mirrored", stillLabels.get(3));
        expectEq("Offsets: left 17, top 50", stillLabels.get(4));
    });

    it("TheLabelsOfAPictureOfTheHudTellItsOffsets", () => {
        // Arrange
        const names = new ArrayList<string>();
        names.add("STFST01");
        const frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpTestTextures.pictureOf(24, 29, -5, -2));
        const face = new DoomTextureLump(
            "STFST01",
            DoomTextureLump.HUD,
            808,
            "",
            names,
            new ArrayList<string>(),
            frames,
            0,
        );

        // Action
        const labels = DoomTextureLumpPainter.getLabels(face);

        // Assert
        expectEq(4, labels.size());
        expectEq("Type: HUD", labels.get(1));
        expectEq("Offsets: left -5, top -2", labels.get(3));
    });

    it("TheFramesOfASpriteStandOnTheirOriginWhichHasACyanCross", () => {
        // Arrange: the box of both frames goes from 1 to the left of the origin to 3 to its right, and from 5 above
        // it to 1 under it; the lines of ANIMATION start under the six lines and the picture of the sprite, and the
        // gap
        const sprite = DoomTextureLumpTestTextures.animatedSprite();
        const list = new Gizmo2DDrawList();
        const originX = 1000 - 24 - 4 + 1;
        const originY = 24 + 6 * 26 + 3 + 24 + 2 * 26 + 5;

        // Action: SARGE8 at the tic 0, SARGA2A8 mirrored at the tic 8
        const own = DoomTextureLumpPainter.calculateRectangle(
            sprite,
            DoomTextureLumpPainter.ANIMATION,
            0,
            1000,
            700,
            MEASURER,
        );
        const other = DoomTextureLumpPainter.calculateRectangle(
            sprite,
            DoomTextureLumpPainter.ANIMATION,
            8,
            1000,
            700,
            MEASURER,
        );
        DoomTextureLumpPainter.paint(list, sprite, 0, 1000, 700, MEASURER);

        // Assert: each frame at its offsets from the origin; two lines of a cross in BIG and two in ANIMATION
        expectEq(originX - 1, own[0]);
        expectEq(originY - 3, own[1]);
        expectEq(originX + 1, own[2]);
        expectEq(originY, own[3]);
        expectEq(originX - 1, other[0]);
        expectEq(originY - 5, other[1]);
        expectEq(originX + 3, other[2]);
        expectEq(originY + 1, other[3]);
        let cyanLines = 0;
        for (const primitive of list.getPrimitivesInDrawingOrder()) {
            const color = primitive.getColor();
            if (color !== null && color.r() === 0.0 && color.g() === 1.0 && color.b() === 1.0) {
                cyanLines++;
            }
        }
        expectEq(4, cyanLines);
    });
});
