package vsdk.toolkit.io.image;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.palette.RGBColorPalette;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of ImagePersistencePcx.
*/
class ImagePersistencePcxTest
{
    @Test
    void writesTheHeaderTheIndexesAndThePalette() throws IOException
    {
        // Arrange: a 3 x 2 image whose index 0xC5 needs a run of 1, and a palette whose color i is (i, 255 - i, 7)
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        final int[] values = { 1, 0xC5, 3, 0xBF, 0, 0xFF };
        for ( int i = 0; i < 6; i++ ) {
            indexes.add(values[i]);
        }
        RGBColorPalette palette = new RGBColorPalette();
        palette.init(ImagePersistencePcx.COLORS);
        for ( int i = 0; i < ImagePersistencePcx.COLORS; i++ ) {
            palette.setColorAt(i, i / 255.0, (255 - i) / 255.0, 7 / 255.0);
        }
        ArrayList<Integer> written = new ArrayList<Integer>();

        // Action
        {
            ByteArrayOutputStream bytes = new ByteArrayOutputStream();
            FilePersistenceElement out = new FilePersistenceElement(bytes);
            ImagePersistencePcx.exportIndexedImage(out, indexes, 3, 2, palette);
            final byte[] array = bytes.toByteArray();
            for ( int i = 0; i < bytes.size(); i++ ) {
                written.add(array[i] & 0xFF);
            }
        }

        // Assert
        final int pixels = ImagePersistencePcx.HEADER_SIZE;
        expectEq(pixels + 8 + 1 + 3 * ImagePersistencePcx.COLORS, written.size());
        expectEq(0x0A, written.get(0));
        expectEq(5, written.get(1));
        expectEq(2, written.get(8));
        expectEq(1, written.get(10));
        expectEq(1, written.get(65));
        expectEq(3, written.get(66));
        expectEq(2, written.get(68));
        final int[] expected = { 1, 0xC1, 0xC5, 3, 0xBF, 0, 0xC1, 0xFF };
        for ( int i = 0; i < 8; i++ ) {
            expectEq(expected[i], written.get(pixels + i), "" + i);
        }
        expectEq(ImagePersistencePcx.PALETTE_MARKER, written.get(pixels + 8));
        expectEq(200, written.get(pixels + 9 + 3 * 200));
        expectEq(55, written.get(pixels + 9 + 3 * 200 + 1));
        expectEq(7, written.get(pixels + 9 + 3 * 200 + 2));
    }
}
