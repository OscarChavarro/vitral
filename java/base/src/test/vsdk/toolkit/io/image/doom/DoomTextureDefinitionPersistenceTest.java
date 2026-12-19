package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceOperation;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.doom.DoomPatchNames;
import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomTextureDefinition;

import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomTextureDefinitionPersistence, with their helpers.
*/
class DoomTextureDefinitionPersistenceTest
{
    private static byte[] toArray(ArrayList<Integer> bytes)
    {
        byte[] array = new byte[bytes.size()];
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(int)bytes.get(i);
        }
        return array;
    }

    static void addShort(ArrayList<Integer> bytes, int value)
    {
        bytes.add(value & 0xff);
        bytes.add((value >> 8) & 0xff);
    }

    static void addInt(ArrayList<Integer> bytes, int value)
    {
        addShort(bytes, value & 0xffff);
        addShort(bytes, (value >> 16) & 0xffff);
    }

    static void addName(ArrayList<Integer> bytes, String name)
    {
        for ( int i = 0; i < 8; i++ ) {
            bytes.add(i < name.length() ? name.charAt(i) & 0xFF : 0);
        }
    }

    /**
    A TEXTURE1 of Doom with the texture WALL of 16 x 8 and a patch at (-2, 1),
    the patch of the index of PNAMES
    */
    static ArrayList<Integer> oneTexture(int patch)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addInt(bytes, 1);
        addInt(bytes, 8);
        addName(bytes, "WALL");
        addInt(bytes, 0);
        addShort(bytes, 16);
        addShort(bytes, 8);
        addInt(bytes, 0);
        addShort(bytes, 1);
        addShort(bytes, -2);
        addShort(bytes, 1);
        addShort(bytes, patch);
        addShort(bytes, 1);
        addShort(bytes, 0);
        return bytes;
    }

    /**
    A TEXTURE1 of Strife with a texture of one patch and another of two: its records have no unused fields
    */
    static ArrayList<Integer> texturesOfStrife()
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addInt(bytes, 2);
        addInt(bytes, 12);
        addInt(bytes, 36);
        for ( int i = 1; i <= 2; i++ ) {
            addName(bytes, "BRKGRY0" + i);
            addInt(bytes, 0);
            addShort(bytes, 64);
            addShort(bytes, 128);
            addShort(bytes, i);
            for ( int p = 0; p < i; p++ ) {
                addShort(bytes, 8 * p);
                addShort(bytes, 0);
                addShort(bytes, p);
            }
        }
        return bytes;
    }

    static ArrayList<DoomTextureDefinition> importDefinitions(ArrayList<Integer> bytes, DoomPatchNames patchNames)
        throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return DoomTextureDefinitionPersistence.importTextureDefinitions(in, bytes.size(), patchNames);
    }

    /**
    The definition of the name in TEXTURE1 of a WAD file of the tests; its name is empty when the file is not there
    */
    static DoomTextureDefinition findDefinition(String fileName, String name) throws IOException
    {
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            return new DoomTextureDefinition();
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final WadLump pnames = directory.getLump(directory.findLump("PNAMES"));
        in.seek(pnames.getPosition());
        final DoomPatchNames names = DoomTextureDefinitionPersistence.importPatchNames(in, pnames.getSize());
        final WadLump texture1 = directory.getLump(directory.findLump("TEXTURE1"));
        in.seek(texture1.getPosition());
        final ArrayList<DoomTextureDefinition> definitions =
            DoomTextureDefinitionPersistence.importTextureDefinitions(in, texture1.getSize(), names);
        in.close();
        for ( int i = 0; i < definitions.size(); i++ ) {
            if ( definitions.get(i).getName().equals(name) ) {
                return definitions.get(i);
            }
        }
        return new DoomTextureDefinition("not found", 0, 0, new ArrayList<DoomPatchPlacement>());
    }

    @Test
    void readsTheNamesOfThePatches() throws IOException
    {
        // Arrange
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addInt(bytes, 2);
        addName(bytes, "WALL00_1");
        addName(bytes, "DOOR2");
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));

        // Action
        final DoomPatchNames names = DoomTextureDefinitionPersistence.importPatchNames(in, bytes.size());

        // Assert
        expectEq(2, names.getCount());
        expectEq("WALL00_1", names.getName(0));
        expectEq("DOOR2", names.getName(1));
    }

    @Test
    void labelsTheCountAndTheNamesOfThePatches() throws IOException
    {
        // Arrange
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addInt(bytes, 2);
        addName(bytes, "WALL00_1");
        addName(bytes, "DOOR2");
        StringBuilder read = new StringBuilder();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(toArray(bytes)), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_START ) {
                    read.append(e.labelName() + ":" + e.labelType() + "@" + e.offset() + " ");
                }
                else if ( e.operation() == PersistenceOperation.READ ) {
                    read.append(e.length() + "@" + e.offset() + " ");
                }
            });

        // Action
        DoomTextureDefinitionPersistence.importPatchNames(in, bytes.size());

        // Assert: the count alone, and then one read for each name
        expectEq("patchNames:vsdk.toolkit.media.doom.DoomPatchNames@0 4@0 names:java.lang.String[]@4 8@4 8@12 ",
            read.toString());
    }

    @Test
    void aTableWithoutTheNamesThatItCountsIsNotRead()
    {
        // Arrange: three names counted and one there, and a count that is no signed integer
        final int[] counts = { 3, 0xFFFFFFFF };

        for ( int i = 0; i < counts.length; i++ ) {
            ArrayList<Integer> bytes = new ArrayList<Integer>();
            addInt(bytes, counts[i]);
            addName(bytes, "WALL00_1");
            FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));

            // Action
            String message = "";
            try {
                DoomTextureDefinitionPersistence.importPatchNames(in, bytes.size());
            }
            catch ( IOException e ) {
                message = e.getMessage();
            }

            // Assert
            expectEq("DoomTextureDefinitionPersistence: the count of patch names is not valid", message);
        }
    }

    @Test
    void readsATextureAndItsPatches() throws IOException
    {
        // Arrange
        DoomPatchNames patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");

        // Action
        final ArrayList<DoomTextureDefinition> definitions = importDefinitions(oneTexture(1), patchNames);

        // Assert
        expectEq(1, definitions.size());
        final DoomTextureDefinition wall = definitions.get(0);
        expectEq("WALL", wall.getName());
        expectEq(16, wall.getWidth());
        expectEq(8, wall.getHeight());
        expectEq(1, wall.getPatches().size());
        expectEq("SECOND", wall.getPatches().get(0).getPatchName());
        expectEq(1, wall.getPatches().get(0).getPatchIndex());
        expectEq(-2, wall.getPatches().get(0).getOriginX());
        expectEq(1, wall.getPatches().get(0).getOriginY());
    }

    @Test
    void labelsEachFieldAndTellsTheNameOfTheIndexOfAPatch() throws IOException
    {
        // Arrange
        DoomPatchNames patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");
        final ArrayList<Integer> bytes = oneTexture(1);
        StringBuilder read = new StringBuilder();
        MonitoredPersistenceElement in = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(toArray(bytes)), e -> {
                if ( e.operation() == PersistenceOperation.LABEL_START ) {
                    read.append(e.labelName() + "( ");
                }
                else if ( e.operation() == PersistenceOperation.LABEL_END ) {
                    read.append((e.value() == null || e.value().isEmpty() ? "" : "'" + e.value() + "' ") + ") ");
                }
                else if ( e.operation() == PersistenceOperation.READ ) {
                    read.append(e.length() + "@" + e.offset() + " ");
                }
                else {
                    read.append(e.operation() + " ");
                }
            });

        // Action
        DoomTextureDefinitionPersistence.importTextureDefinitions(in, bytes.size(), patchNames);

        // Assert: every field is one read, and nothing is sought
        expectEq("textureDefinitions( 4@0 offsets( 4@4 ) textures( texture( 8@8 4@16 2@20 2@22 4@24 2@28 " +
            "patches( patch( 2@30 2@32 patchIndex( 2@34 '1: SECOND' ) 2@36 2@38 'SECOND at (-2, 1)' ) ) ) ) ) ",
            read.toString());
    }

    @Test
    void readsTheTexturesOfStrife() throws IOException
    {
        // Arrange
        DoomPatchNames patchNames = new DoomPatchNames();
        patchNames.add("FIRST");
        patchNames.add("SECOND");

        // Action
        final ArrayList<DoomTextureDefinition> definitions = importDefinitions(texturesOfStrife(), patchNames);

        // Assert
        expectEq(2, definitions.size());
        expectEq("BRKGRY02", definitions.get(1).getName());
        expectEq(128, definitions.get(1).getHeight());
        expectEq(2, definitions.get(1).getPatches().size());
        expectEq(8, definitions.get(1).getPatches().get(1).getOriginX());
        expectEq("SECOND", definitions.get(1).getPatches().get(1).getPatchName());
    }

    @Test
    void aTextureOrAPatchOutOfTheLumpIsNotRead()
    {
        // Arrange: a texture after the end, and a texture with more patches than the lump
        final ArrayList<Integer> farTexture = oneTexture(0);
        farTexture.set(4, 40);
        final ArrayList<Integer> manyPatches = oneTexture(0);
        manyPatches.set(28, 2);
        ArrayList<ArrayList<Integer>> lumps = new ArrayList<ArrayList<Integer>>();
        lumps.add(farTexture);
        lumps.add(manyPatches);
        final String[] expected = { "a texture is out of the lump", "a texture has patches out of the lump" };
        DoomPatchNames patchNames = new DoomPatchNames();
        patchNames.add("FIRST");

        for ( int i = 0; i < expected.length; i++ ) {
            // Action
            String message = "";
            try {
                importDefinitions(lumps.get(i), patchNames);
            }
            catch ( IOException e ) {
                message = e.getMessage();
            }

            // Assert
            expectEq("DoomTextureDefinitionPersistence: " + expected[i], message);
        }
    }

    @Test
    void aTextureWhosePatchIsNotInPnamesIsNotRead()
    {
        // Arrange
        DoomPatchNames patchNames = new DoomPatchNames();
        patchNames.add("FIRST");

        // Action
        String message = "";
        try {
            importDefinitions(oneTexture(5), patchNames);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomTextureDefinitionPersistence: a texture refers to a patch that PNAMES has not", message);
    }

    @Test
    void readsATextureOfDoom() throws IOException
    {
        // Arrange and action
        final DoomTextureDefinition doom = findDefinition("doom.wad", "STARTAN3");
        if ( doom.getName().isEmpty() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }

        // Assert
        expectEq(128, doom.getWidth());
        expectEq(128, doom.getHeight());
        expectEq(2, doom.getPatches().size());
    }
}
