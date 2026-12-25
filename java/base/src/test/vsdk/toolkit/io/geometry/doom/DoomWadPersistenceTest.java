package vsdk.toolkit.io.geometry.doom;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectThrow;

/**
The tests of DoomWadPersistence, with their helpers.
*/
class DoomWadPersistenceTest
{
    private static final int HEADER_SIZE = 12;
    private static final int LUMP_SIZE = 4;

    static void addInt(ByteArrayOutputStream bytes, int value)
    {
        for ( int i = 0; i < 4; i++ ) {
            bytes.write((value >> (8 * i)) & 0xFF);
        }
    }

    static void addText(ByteArrayOutputStream bytes, String text, int size)
    {
        final byte[] characters = text.getBytes(StandardCharsets.ISO_8859_1);
        for ( int i = 0; i < size; i++ ) {
            bytes.write(i < characters.length ? characters[i] : 0);
        }
    }

    /**
    A WAD whose lumps are one integer 0: a table that counts no elements
    */
    static byte[] wadOf(String[] names)
    {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addText(bytes, "PWAD", 4);
        addInt(bytes, names.length);
        addInt(bytes, HEADER_SIZE + LUMP_SIZE * names.length);
        for ( int i = 0; i < names.length; i++ ) {
            addInt(bytes, 0);
        }
        for ( int i = 0; i < names.length; i++ ) {
            addInt(bytes, HEADER_SIZE + LUMP_SIZE * i);
            addInt(bytes, LUMP_SIZE);
            addText(bytes, names[i], 8);
        }
        return bytes.toByteArray();
    }

    /**
    The folders and the lumps of contents, in the order in which they are read, each one after the > of its depth
    */
    static String contentsOf(byte[] wad) throws IOException
    {
        StringBuilder contents = new StringBuilder();
        Map<Integer, Integer> depths = new HashMap<Integer, Integer>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(wad), e -> {
            if ( e.operation() != PersistenceOperation.LABEL_START ) {
                return;
            }
            final Integer parent = depths.get(e.parentLabelId());
            if ( e.labelName().equals("contents") ) {
                depths.put(e.labelId(), 0);
            }
            else if ( parent != null && parent < 2 ) {
                depths.put(e.labelId(), parent + 1);
                contents.append(">".repeat(parent + 1) + e.labelName() + ":" + e.labelType() + " ");
            }
        });
        DoomWadPersistence.importWad(in);
        return contents.toString();
    }

    @Test
    void putsTheTablesOfThePatchesInAFolderAndReadsTheirNamesFirst() throws IOException
    {
        // Arrange
        final String[] names = { "TEXTURE1", "TEXTURE2", "PNAMES" };

        // Action
        final String contents = contentsOf(wadOf(names));

        // Assert
        expectEq(">Patches:patchTables >>PNAMES:vsdk.toolkit.media.doom.DoomPatchNames " +
            ">>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] " +
            ">>TEXTURE2:vsdk.toolkit.media.doom.DoomTextureDefinition[] ", contents);
    }

    /**
    The names of the labels inside the maps
    */
    private static String mapLabelsOf(byte[] wad) throws IOException
    {
        StringBuilder labels = new StringBuilder();
        Set<Integer> maps = new HashSet<Integer>();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(FilePersistenceElement.ofBytes(wad), e -> {
            if ( e.operation() != PersistenceOperation.LABEL_START ) {
                return;
            }
            if ( "map".equals(e.labelType()) ) {
                maps.add(e.labelId());
            }
            else if ( maps.contains(e.parentLabelId()) &&
                (e.labelName().equals(DoomWadPersistence.GEOMETRY) ||
                 e.labelName().equals(DoomWadPersistence.BSP_2D)) ) {
                labels.append(e.labelName()).append(' ');
            }
        });
        DoomWadPersistence.importWad(in);
        return labels.toString();
    }

    @Test
    void given_aLumpOfEachKind_when_reading_then_putsThemInTheFoldersOfTheirKinds() throws IOException
    {
        // Arrange
        final String[] names = {
            "PLAYPAL", "COLORMAP", "ENDOOM", "DEMO1", "E1M1", "THINGS", "LINEDEFS", "SIDEDEFS",
            "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS", "REJECT", "BLOCKMAP", "TEXTURE1",
            "GENMIDI", "DMXGUS", "D_E1M1", "DSPISTOL", "DPPISTOL", "TITLEPIC", "STBAR", "STCFN033",
            "S_START", "TROOA1", "S_END", "P_START", "WALL00", "P_END", "F_START", "FLOOR0", "F_END",
            "AASHITTY" };

        // Action
        final String contents = contentsOf(wadOf(names));

        // Assert
        expectEq(">PLAYPAL:vsdk.toolkit.media.palette.RGBColorPalette[] " +
            ">COLORMAP:vsdk.toolkit.media.doom.DoomColorMaps " +
            ">GUI:guiPictures >>ENDOOM:vsdk.toolkit.media.doom.DoomTextScreen >>TITLEPIC:guiPicture " +
            ">Demos:demos >>DEMO1:vsdk.toolkit.physics.doom.DoomDemo " +
            ">Levels:maps >>E1M1:map " +
            ">Patches:patchTables >>TEXTURE1:vsdk.toolkit.media.doom.DoomTextureDefinition[] " +
            ">GENMIDI:vsdk.toolkit.media.music.synthesis.FmInstrumentBank " +
            ">DMXGUS:gusPatches >>patches:vsdk.toolkit.media.music.synthesis.SampledInstrumentMap " +
            ">MIDI:songs >>D_E1M1:vsdk.toolkit.media.music.MidiSequence " +
            ">Sounds:sounds >>DSPISTOL:sound >>DPPISTOL:pcSpeakerSound " +
            ">HUD:hudPictures >>STBAR:hudPicture " +
            ">FONT:fontPictures >>STCFN033:fontPicture " +
            ">Sprites:sprites >>TROOA1:sprite " +
            ">WallTextures:wallPatches >>WALL00:wallPatch " +
            ">FlatTextures:flats >>FLOOR0:flat " +
            ">AASHITTY:picture >>picture:vsdk.toolkit.media.doom.DoomPicture ", contents);
    }

    @Test
    void given_mapsOfOtherFormats_when_reading_then_onlyTheOnesOfDoomHaveGeometryAndBsp() throws IOException
    {
        // Arrange: a map of Doom, one of Hexen (it ends with BEHAVIOR) and a marker without its lumps
        final String[] names = {
            "E1M1", "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS",
            "REJECT", "BLOCKMAP",
            "MAP01", "THINGS", "LINEDEFS", "SIDEDEFS", "VERTEXES", "SEGS", "SSECTORS", "NODES", "SECTORS",
            "REJECT", "BLOCKMAP",
            "BEHAVIOR", "MAP02" };

        // Action
        final String labels = mapLabelsOf(wadOf(names));

        // Assert
        expectEq("Geometry Bsp2D ", labels);
    }

    @Test
    void given_aPalette_when_reading_then_readsAllOfItsBytes() throws IOException
    {
        // Arrange: a palette of 256 colors of 3 bytes
        final int paletteSize = 768;
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addText(bytes, "PWAD", 4);
        addInt(bytes, 1);
        addInt(bytes, HEADER_SIZE + paletteSize);
        for ( int i = 0; i < paletteSize; i++ ) {
            bytes.write(i & 0xFF);
        }
        addInt(bytes, HEADER_SIZE);
        addInt(bytes, paletteSize);
        addText(bytes, "PLAYPAL", 8);
        final long[] bytesRead = {0};
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(bytes.toByteArray()), e -> {
                if ( e.operation() == PersistenceOperation.READ ) {
                    bytesRead[0] += e.length();
                }
            });

        // Action
        DoomWadPersistence.importWad(in);

        // Assert
        expectEq((long)bytes.size(), bytesRead[0]);
    }

    @Test
    void given_aDirectoryAfterTheEndOfTheFile_when_reading_then_fails()
    {
        // Arrange
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addText(bytes, "PWAD", 4);
        addInt(bytes, 1);
        addInt(bytes, 1000);

        // Action / Assert
        expectThrow(IOException.class, () -> DoomWadPersistence.importWad(
            FilePersistenceElement.ofBytes(bytes.toByteArray())));
    }
}
