package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.media.doom.DoomTextureDefinition;
import vsdk.toolkit.media.doom.DoomTextureLumpTestTextures;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureCompositionLayout and DoomTextureCompositionPainter, with a measurer of 10 pixels per
character.
*/
class DoomTextureCompositionPainterTest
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

    /**
    DOOR, of 64 x 64, with a patch of 64 x 64 and another one of 32 x 32 that goes out of its left and bottom sides
    */
    private static DoomTextureComposition twoPatches()
    {
        ArrayList<DoomPatchPlacement> placements = new ArrayList<DoomPatchPlacement>();
        placements.add(new DoomPatchPlacement("WALL", 0, 0, 7));
        placements.add(new DoomPatchPlacement("SIGN", -8, 48, 9));
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        pictures.add(DoomTextureLumpTestTextures.pictureOf(64, 64));
        pictures.add(DoomTextureLumpTestTextures.pictureOf(32, 32));
        return new DoomTextureComposition("TEXTURE1", 3, new DoomTextureDefinition("DOOR", 64, 64, placements),
            pictures);
    }

    /**
    LITE, of 32 x 128, with a number of patches of 8 x 8
    */
    private static DoomTextureComposition manyPatches(int count)
    {
        ArrayList<DoomPatchPlacement> placements = new ArrayList<DoomPatchPlacement>();
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        for ( int p = 0; p < count; p++ ) {
            placements.add(new DoomPatchPlacement("LITE" + p, 8 * (p % 4), 8 * (p / 4), p));
            pictures.add(DoomTextureLumpTestTextures.pictureOf(8, 8));
        }
        return new DoomTextureComposition("TEXTURE1", 0, new DoomTextureDefinition("LITE", 32, 128, placements),
            pictures);
    }

    private static void expectRectangle(int left, int top, int right, int bottom, int[] r)
    {
        expectEq(left, r[0]);
        expectEq(top, r[1]);
        expectEq(right, r[2]);
        expectEq(bottom, r[3]);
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

    @Test
    void theLabelsTellTheTextureAndThePlaceOfEachPatch()
    {
        // Action
        final ArrayList<String> labels = DoomTextureCompositionPainter.getLabels(twoPatches());
        final ArrayList<String> patch = DoomTextureCompositionPainter.getPatchLabels(twoPatches(), 1);
        final ArrayList<String> tile = DoomTextureCompositionPainter.getTileLabels(twoPatches(), 1, true);
        final ArrayList<String> number = DoomTextureCompositionPainter.getTileLabels(twoPatches(), 1, false);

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
    }

    @Test
    void thePatchesAreTakenApartAndFramedInsideTheTexture()
    {
        // Action
        final DoomTextureCompositionLayout layout =
            new DoomTextureCompositionLayout(twoPatches(), 1200, 700, MEASURER);
        final int[] texture = layout.getTextureRectangle();
        final int scale = layout.getTextureScale();
        final int[] wall = layout.getPatchRectangle(0);
        final int[] sign = layout.getPatchRectangle(1);

        // Assert: the pictures have whole factors, do not touch, and the frames are cut to the texture
        expectTrue(layout.isDetailed());
        expectTrue(layout.getPatchScale() >= 1.0 && layout.getPatchScale() <= scale);
        expectEq(64 * scale, texture[2] - texture[0]);
        expectEq((int)(64 * layout.getPatchScale()), wall[2] - wall[0]);
        expectEq((int)(32 * layout.getPatchScale()), sign[3] - sign[1]);
        expectTrue(wall[0] >= texture[2] || wall[1] >= texture[3]);
        expectTrue(sign[0] >= wall[2] || sign[1] >= wall[3]);
        expectTrue(Math.max(wall[2], sign[2]) <= 1200 - 24 - layout.getColumnWidth());
        expectTrue(texture[0] >= 24 && texture[1] >= 24 && Math.max(wall[3], sign[3]) <= 700 - 24);
        expectRectangle(texture[0], texture[1], texture[2], texture[3], layout.getPatchFrame(0));
        expectRectangle(texture[0], texture[1] + 48 * scale, texture[0] + 24 * scale, texture[3],
            layout.getPatchFrame(1));
    }

    @Test
    void manyPatchesHaveOnlyTheirNumbersWhenTheirLinesDoNotFit()
    {
        // Arrange: in the small viewport the lines of the patches do not fit
        final DoomTextureComposition composition = manyPatches(64);

        // Action
        final DoomTextureCompositionLayout large =
            new DoomTextureCompositionLayout(composition, 3000, 1400, MEASURER);
        final DoomTextureCompositionLayout small = new DoomTextureCompositionLayout(composition, 900, 700, MEASURER);

        // Assert
        expectTrue(large.isDetailed());
        expectTrue(!small.isDetailed());
        for ( int p = 0; p < 64; p++ ) {
            final int[] tile = small.getPatchRectangle(p);
            expectTrue(tile[2] <= 900 - 24 - small.getColumnWidth() && tile[3] <= 700 - 24);
        }
    }

    @Test
    void theSelectedPatchHasItsLinesInTheColumnAndAMissingOneSaysSo()
    {
        // Arrange
        ArrayList<DoomPatchPlacement> placements = new ArrayList<DoomPatchPlacement>();
        placements.add(new DoomPatchPlacement("GONE", 0, 0, 2));
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        pictures.add(new DoomPicture());
        final DoomTextureComposition gone = new DoomTextureComposition("TEXTURE2", 0,
            new DoomTextureDefinition("LOST", 64, 64, placements), pictures);
        final DoomTextureCompositionLayout layout = new DoomTextureCompositionLayout(gone, 1200, 700, MEASURER);
        Gizmo2DDrawList selected = new Gizmo2DDrawList();
        Gizmo2DDrawList whole = new Gizmo2DDrawList();

        // Action
        DoomTextureCompositionPainter.paint(selected, gone, layout, 0, 1200, MEASURER);
        DoomTextureCompositionPainter.paint(whole, gone, layout, -1, 1200, MEASURER);

        // Assert
        expectTrue(layout.getPatchFrame(0) == null);
        expectTrue(hasLabel(selected, "patch[0]: GONE"));
        expectTrue(hasLabel(selected, "not in the WAD"));
        expectTrue(!hasLabel(whole, "patch[0]: GONE"));
        expectTrue(hasLabel(whole, "0: GONE"));
        expectTrue(hasLabel(whole, "64 x 64 pixels, 1 patch"));
    }
}
