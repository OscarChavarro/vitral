package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.palette.RGBColorPalette;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of DoomPalettePersistence, with their helpers.
*/
class DoomPalettePersistenceTest
{
    /**
    The color of the palette in bytes
    */
    static void expectColor(RGBColorPalette palette, int index, int red, int green, int blue)
    {
        final ColorRgb color = palette.getColorAt(index);
        expectNe(null, color);
        expectEq(red, (int)(color.r() * 255.0 + 0.5), "color " + index);
        expectEq(green, (int)(color.g() * 255.0 + 0.5), "color " + index);
        expectEq(blue, (int)(color.b() * 255.0 + 0.5), "color " + index);
    }

    @Test
    void readsTheFirstPaletteOfPlaypal() throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final WadLump playpal = directory.getLump(directory.findLump("PLAYPAL"));
        in.seek(playpal.getPosition());

        // Action
        RGBColorPalette palette = DoomPalettePersistence.importPalette(in, playpal.getSize());
        in.close();

        // Assert
        expectEq(256, palette.size());
        expectColor(palette, 0, 0, 0, 0);
        expectColor(palette, 1, 31, 23, 11);
        expectColor(palette, 4, 255, 255, 255);
    }

    @Test
    void aLumpShorterThanAPaletteIsNotRead()
    {
        // Arrange
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < 100; i++ ) {
            bytes.add(0);
        }
        FilePersistenceElement in = FilePersistenceElement.ofBytes(new byte[bytes.size()]);

        // Action
        String message = "";
        try {
            DoomPalettePersistence.importPalette(in, bytes.size());
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomPalettePersistence: the lump is shorter than a palette", message);
    }

    @Test
    void readsAllThePalettesOfALump() throws IOException
    {
        // Arrange: 2 palettes whose color i is (i, 255 - i, 10) and (i, 255 - i, 20), and 5 bytes more
        final byte[] bytes = new byte[2 * 768 + 5];
        for ( int i = 0; i < 512; i++ ) {
            bytes[3 * i] = (byte)i;
            bytes[3 * i + 1] = (byte)(255 - (i & 0xFF));
            bytes[3 * i + 2] = (byte)(i < 256 ? 10 : 20);
        }

        // Action
        final ArrayList<RGBColorPalette> palettes =
            DoomPalettePersistence.importPalettes(FilePersistenceElement.ofBytes(bytes), bytes.length);

        // Assert
        expectEq(2, palettes.size());
        expectColor(palettes.get(0), 7, 7, 248, 10);
        expectColor(palettes.get(1), 200, 200, 55, 20);
    }

    @Test
    void aPaletteThatIsNotThereIsReported()
    {
        // Arrange: a palette and a half
        final byte[] bytes = new byte[768 + 384];

        for ( int length : new int[] { 100, 2 * 768 } ) {
            // Action
            String message = "";
            try {
                DoomPalettePersistence.importPalettes(FilePersistenceElement.ofBytes(bytes), length);
            }
            catch ( IOException e ) {
                message = e.getMessage();
            }

            // Assert
            expectEq(length == 100 ? "DoomPalettePersistence: the lump is shorter than a palette"
                : "DoomPalettePersistence: can not read the lump", message);
        }
    }
}
