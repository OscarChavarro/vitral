package vsdk.toolkit.io.image.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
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

    static ArrayList<DoomTextureDefinition> importDefinitions(ArrayList<Integer> bytes, ArrayList<String> patchNames)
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
        final ArrayList<String> names = DoomTextureDefinitionPersistence.importPatchNames(in, pnames.getSize());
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
        final ArrayList<String> names = DoomTextureDefinitionPersistence.importPatchNames(in, bytes.size());

        // Assert
        expectEq(2, names.size());
        expectEq("WALL00_1", names.get(0));
        expectEq("DOOR2", names.get(1));
    }

    @Test
    void readsATextureAndItsPatches() throws IOException
    {
        // Arrange
        ArrayList<String> patchNames = new ArrayList<String>();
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
        expectEq(-2, wall.getPatches().get(0).getOriginX());
        expectEq(1, wall.getPatches().get(0).getOriginY());
    }

    @Test
    void aTextureWhosePatchIsNotInPnamesIsNotRead()
    {
        // Arrange
        ArrayList<String> patchNames = new ArrayList<String>();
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
