package vsdk.toolkit.media.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.image.RGBAPixel;
import vsdk.toolkit.media.palette.RGBColorPalette;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomSkyFaces, with their helpers.
*/
class DoomSkyFacesTest
{
    /**
    A sky of a turn, 1024 x 128: four bands of 256 columns (the indexes 10 to
    13, from +x counterclockwise) over the horizon (rows up to 100), and the index
    200 under it
    */
    static DoomPicture bands()
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int y = 0; y < 128; y++ ) {
            for ( int x = 0; x < 1024; x++ ) {
                indexes.add(y < 100 ? 10 + x / 256 : 200);
                opaque.add(1);
            }
        }
        return new DoomPicture(1024, 128, 0, 0, indexes, opaque);
    }

    /**
    The red of a texel of a face; the palette has a red of i for the index i
    */
    static int redOf(DoomSkyFaces faces, int face, int x, int y)
    {
        RGBAPixel pixel = new RGBAPixel();
        faces.getFace(face).getPixelRgba(x, y, pixel);
        expectEq(255, pixel.getA() & 0xFF);
        return pixel.getR() & 0xFF;
    }

    @Test
    void eachSideShowsItsQuarterOfTheTurnOverTheHorizon()
    {
        // Arrange
        RGBColorPalette palette = new RGBColorPalette();
        for ( int i = 0; i < 256; i++ ) {
            palette.setColorAt(i, i / 255.0, 0.0, 0.0);
        }

        // Action
        final DoomSkyFaces faces = new DoomSkyFaces(bands(), palette, 64);

        // Assert: over the horizon, just counterclockwise from +x is the band 0,
        // from +y the band 1, from -x the band 2 and from -y the band 3 (the
        // texel 31 is just at the left of the middle of a face, the texel 32 just
        // at its right); under it and on the face down, the last row
        expectEq(10, redOf(faces, DoomSkyFaces.RIGHT, 31, 20));
        expectEq(11, redOf(faces, DoomSkyFaces.FRONT, 31, 20));
        expectEq(12, redOf(faces, DoomSkyFaces.LEFT, 31, 20));
        expectEq(13, redOf(faces, DoomSkyFaces.BACK, 31, 20));
        expectEq(13, redOf(faces, DoomSkyFaces.RIGHT, 32, 20));
        expectEq(10, redOf(faces, DoomSkyFaces.FRONT, 32, 20));
        expectEq(200, redOf(faces, DoomSkyFaces.FRONT, 32, 40));
        expectEq(200, redOf(faces, DoomSkyFaces.DOWN, 10, 50));
    }

    @Test
    void anEmptySkyGivesBlackFaces()
    {
        // Arrange
        RGBColorPalette palette = new RGBColorPalette();

        // Action
        final DoomSkyFaces faces = new DoomSkyFaces(new DoomPicture(), palette, 8);

        // Assert
        expectEq(0, redOf(faces, DoomSkyFaces.UP, 3, 3));
        expectEq(8, faces.getFace(DoomSkyFaces.UP).getXSize());
    }
}
