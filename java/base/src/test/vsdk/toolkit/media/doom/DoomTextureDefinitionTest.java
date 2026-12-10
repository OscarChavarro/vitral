package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextureDefinition, with their helpers.
*/
class DoomTextureDefinitionTest
{
    /**
    A picture of the size whose texels all have the index, but the transparent one at (hole, hole)
    */
    static DoomPicture filled(int size, int index, int hole)
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int y = 0; y < size; y++ ) {
            for ( int x = 0; x < size; x++ ) {
                indexes.add(index & 0xFF);
                opaque.add(x == hole && y == hole ? 0 : 1);
            }
        }
        return new DoomPicture(size, size, 0, 0, indexes, opaque);
    }

    @Test
    void composesItsPatchesInOrderCutToTheTexture()
    {
        // Arrange: a texture of 4 x 3 with a patch of 2 x 2 (index 1) half outside
        // on the left and one of 2 x 2 (index 2, its top left texel transparent)
        // at (1, 1), drawn after it
        ArrayList<DoomPatchPlacement> patches = new ArrayList<DoomPatchPlacement>();
        patches.add(new DoomPatchPlacement("ONE", -1, 0));
        patches.add(new DoomPatchPlacement("TWO", 0, 1));
        final DoomTextureDefinition definition = new DoomTextureDefinition("WALL", 4, 3, patches);
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        pictures.add(filled(2, 1, -1));
        pictures.add(filled(2, 2, 0));

        // Action
        final DoomPicture texture = definition.compose(pictures);

        // Assert: the texel (0, 1) keeps the first patch under the hole of the second one
        expectEq(4, texture.getWidth());
        expectEq(3, texture.getHeight());
        expectEq(1, texture.getIndex(0, 0));
        expectEq(1, texture.getIndex(0, 1));
        expectEq(2, texture.getIndex(1, 1));
        expectEq(2, texture.getIndex(0, 2));
        expectEq(2, texture.getIndex(1, 2));
        expectFalse(texture.isOpaque(1, 0));
        expectFalse(texture.isOpaque(3, 2));
        expectTrue(texture.hasTransparency());
    }

    @Test
    void aMissingPatchLeavesItsTexelsTransparent()
    {
        // Arrange
        ArrayList<DoomPatchPlacement> patches = new ArrayList<DoomPatchPlacement>();
        patches.add(new DoomPatchPlacement("GONE", 0, 0));
        final DoomTextureDefinition definition = new DoomTextureDefinition("WALL", 2, 2, patches);
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        pictures.add(new DoomPicture());

        // Action
        final DoomPicture texture = definition.compose(pictures);

        // Assert
        expectFalse(texture.isOpaque(0, 0));
        expectFalse(texture.isOpaque(1, 1));
    }
}
