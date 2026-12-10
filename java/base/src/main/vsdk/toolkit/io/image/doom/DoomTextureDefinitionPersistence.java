package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomTextureDefinition;

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records. A lump that does not follow it throws
IOException.
*/
public final class DoomTextureDefinitionPersistence
{
    // Sizes of the records: a texture without its patches, and a patch
    private static final int DOOM_TEXTURE_SIZE = 22;
    private static final int DOOM_PATCH_SIZE = 10;
    private static final int STRIFE_TEXTURE_SIZE = 18;
    private static final int STRIFE_PATCH_SIZE = 6;

    private DoomTextureDefinitionPersistence()
    {
    }

    /**
    Whether the textures follow each other with the given sizes of records
    */
    private static boolean hasSizes(DoomLumpBytes lump, int count, int textureSize, int patchSize,
                                    int countOffset) throws IOException
    {
        for ( int i = 0; i + 1 < count; i++ ) {
            final int position = lump.readInt(4 + 4 * i);
            final int next = lump.readInt(4 + 4 * (i + 1));
            if ( position < 0 || position + countOffset + 2 > lump.size() ||
                 next - position != textureSize + patchSize * lump.readShort(position + countOffset) ) {
                return false;
            }
        }
        return true;
    }

    public static ArrayList<String> importPatchNames(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomTextureDefinitionPersistence",
            "java.lang.String", "patch names");
        final int count = lump.readInt(0);
        if ( count < 0 || 4 + 8L * count > lump.size() ) {
            lump.fail("the count of patch names is not valid");
        }
        ArrayList<String> names = new ArrayList<String>();
        for ( int i = 0; i < count; i++ ) {
            names.add(lump.readName(4 + 8 * i));
        }
        return names;
    }

    public static ArrayList<DoomTextureDefinition> importTextureDefinitions(PersistenceElement in, int length,
                                                                          ArrayList<String> patchNames)
        throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomTextureDefinitionPersistence",
            "vsdk.toolkit.media.doom.DoomTextureDefinition", "textures");
        final int count = lump.readInt(0);
        if ( count < 0 || 4 + 4L * count > lump.size() ) {
            lump.fail("the count of textures is not valid");
        }
        // Doom, Heretic and Hexen have the count of patches at 20, Strife at 16
        final boolean strife = !hasSizes(lump, count, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE, 20) &&
            hasSizes(lump, count, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE, 16);
        final int textureSize = strife ? STRIFE_TEXTURE_SIZE : DOOM_TEXTURE_SIZE;
        final int patchSize = strife ? STRIFE_PATCH_SIZE : DOOM_PATCH_SIZE;
        ArrayList<DoomTextureDefinition> textures = new ArrayList<DoomTextureDefinition>();
        for ( int i = 0; i < count; i++ ) {
            final int position = lump.readInt(4 + 4 * i);
            final int patchCount = lump.readShort(position + textureSize - 2);
            ArrayList<DoomPatchPlacement> patches = new ArrayList<DoomPatchPlacement>();
            for ( int p = 0; p < patchCount; p++ ) {
                final int record = position + textureSize + patchSize * p;
                final int patch = lump.readShort(record + 4);
                if ( patch < 0 || patch >= patchNames.size() ) {
                    lump.fail("a texture refers to a patch that PNAMES has not");
                }
                patches.add(new DoomPatchPlacement(patchNames.get(patch), lump.readShort(record),
                    lump.readShort(record + 2)));
            }
            textures.add(new DoomTextureDefinition(lump.readName(position), lump.readShort(position + 12),
                lump.readShort(position + 14), patches));
        }
        return textures;
    }
}
