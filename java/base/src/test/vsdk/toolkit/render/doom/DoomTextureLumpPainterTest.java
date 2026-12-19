package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureLump;
import vsdk.toolkit.media.doom.DoomTextureLumpTestTextures;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureLumpPainter, with a measurer of 10 pixels per character.
*/
class DoomTextureLumpPainterTest
{
    private static final InputGizmo2DPainter.TextMeasurer MEASURER = new InputGizmo2DPainter.TextMeasurer()
    {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return 10 * text.length();
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return fontSize;
        }
    };

    @Test
    void theLabelsTellTheNameTheKindTheSizesAndTheFrame()
    {
        // Action
        final ArrayList<String> flat = DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedFlat());
        final ArrayList<String> patch =
            DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedWallPatch());
        final ArrayList<String> animation =
            DoomTextureLumpPainter.getAnimationLabels(DoomTextureLumpTestTextures.animatedWallPatch(), 2);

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
    }

    @Test
    void theTextureIsAtItsOwnSizeInTheUpperRightCornerAndEnlargedAtItsLeft()
    {
        // Arrange: the widest label, "64 x 64 pixels, 4360 bytes", is 260 pixels wide
        final DoomTextureLump texture = DoomTextureLumpTestTextures.stillWallPatch(64, 64);

        // Action
        final int[] mini = DoomTextureLumpPainter.calculateRectangle(texture, DoomTextureLumpPainter.MINI, 0, 1000,
            700, MEASURER);
        final int[] big = DoomTextureLumpPainter.calculateRectangle(texture, DoomTextureLumpPainter.BIG, 0, 1000,
            700, MEASURER);
        final int scale = DoomTextureLumpPainter.getScale(texture, 1000, 700, MEASURER);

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
    }

    @Test
    void theAnimationPlaysUnderTheTextureAtItsOwnSize()
    {
        // Arrange
        final DoomTextureLump texture = DoomTextureLumpTestTextures.animatedFlat();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action: at the tic 8 it shows NUKAGE3
        final int[] animation = DoomTextureLumpPainter.calculateRectangle(texture, DoomTextureLumpPainter.ANIMATION,
            8, 1000, 700, MEASURER);
        DoomTextureLumpPainter.paint(list, texture, 8, 1000, 700, MEASURER);

        // Assert: under the four lines and the picture of the texture, the gap and its two lines, at the right margin
        expectEq(1000 - 24 - 4, animation[0]);
        expectEq(24 + 4 * 26 + 4 + 24 + 2 * 26, animation[1]);
        expectEq(1000 - 24, animation[2]);
        expectEq(24 + 4 * 26 + 4 + 24 + 2 * 26 + 4, animation[3]);
        expectTrue(hasLabel(list, "Frame 3: NUKAGE3"));
    }

    @Test
    void theLabelsOfASpriteTellItsFrameItsAngleAndItsOffsets()
    {
        // Arrange: the frame A of TROO, seen from the angle 2 and, mirrored, from the angle 8
        ArrayList<String> names = new ArrayList<String>();
        names.add("TROOA2A8");
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpTestTextures.pictureOf(40, 55, 17, 50));
        ArrayList<Boolean> mirrored = new ArrayList<Boolean>();
        mirrored.add(false);
        final DoomTextureLump still = new DoomTextureLump("TROOA2A8", DoomTextureLump.SPRITE, 1564, "TROO", names,
            new ArrayList<String>(), frames, 0, 2, mirrored);

        // Action
        final ArrayList<String> sprite =
            DoomTextureLumpPainter.getLabels(DoomTextureLumpTestTextures.animatedSprite());
        final ArrayList<String> animation =
            DoomTextureLumpPainter.getAnimationLabels(DoomTextureLumpTestTextures.animatedSprite(), 0);
        final ArrayList<String> stillLabels = DoomTextureLumpPainter.getLabels(still);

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
    }

    @Test
    void theLabelsOfAPictureOfTheHudTellItsOffsets()
    {
        // Arrange
        ArrayList<String> names = new ArrayList<String>();
        names.add("STFST01");
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpTestTextures.pictureOf(24, 29, -5, -2));
        final DoomTextureLump face = new DoomTextureLump("STFST01", DoomTextureLump.HUD, 808, "", names,
            new ArrayList<String>(), frames, 0);

        // Action
        final ArrayList<String> labels = DoomTextureLumpPainter.getLabels(face);

        // Assert
        expectEq(4, labels.size());
        expectEq("Type: HUD", labels.get(1));
        expectEq("Offsets: left -5, top -2", labels.get(3));
    }

    @Test
    void theFramesOfASpriteStandOnTheirOriginWhichHasACyanCross()
    {
        // Arrange: the box of both frames goes from 1 to the left of the origin to 3 to its right, and from 5 above
        // it to 1 under it; the lines of ANIMATION start under the six lines and the picture of the sprite, and the
        // gap
        final DoomTextureLump sprite = DoomTextureLumpTestTextures.animatedSprite();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        final int originX = 1000 - 24 - 4 + 1;
        final int originY = 24 + 6 * 26 + 3 + 24 + 2 * 26 + 5;

        // Action: SARGE8 at the tic 0, SARGA2A8 mirrored at the tic 8
        final int[] own = DoomTextureLumpPainter.calculateRectangle(sprite, DoomTextureLumpPainter.ANIMATION, 0,
            1000, 700, MEASURER);
        final int[] other = DoomTextureLumpPainter.calculateRectangle(sprite, DoomTextureLumpPainter.ANIMATION, 8,
            1000, 700, MEASURER);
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
        int cyanLines = 0;
        for ( Gizmo2DDrawList.Primitive primitive : list.getPrimitivesInDrawingOrder() ) {
            final ColorRgb color = primitive.getColor();
            if ( color != null && color.r() == 0.0 && color.g() == 1.0 && color.b() == 1.0 ) {
                cyanLines++;
            }
        }
        expectEq(4, cyanLines);
    }

    private static boolean hasLabel(Gizmo2DDrawList list, String text)
    {
        for ( Gizmo2DDrawList.Primitive primitive : list.getPrimitivesInDrawingOrder() ) {
            if ( text.equals(primitive.getText()) ) {
                return true;
            }
        }
        return false;
    }
}
