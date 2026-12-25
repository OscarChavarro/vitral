package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.doom.DoomPatchNames;
import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomTextureDefinition;

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records, the distances between the offsets. Each field is read
on its own, inside the labels of the textures and the patches, whose texts
tell the index of each patch with its name in PNAMES. A lump that does not
follow the format throws IOException.
*/
public final class DoomTextureDefinitionPersistence
{
    // Sizes of the records: a texture without its patches, and a patch
    private static final int DOOM_TEXTURE_SIZE = 22;
    private static final int DOOM_PATCH_SIZE = 10;
    private static final int STRIFE_TEXTURE_SIZE = 18;
    private static final int STRIFE_PATCH_SIZE = 6;
    private static final int COUNT_SIZE = 4;
    private static final int OFFSET_SIZE = 4;
    private static final int TEXTURE_NAME_SIZE = 8;

    private static final String PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    private static final String NAMES_TYPE = "java.lang.String[]";
    private static final String TEXTURES_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    private static final String TEXTURE_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition";
    private static final String OFFSETS_TYPE = "textureOffsets";
    private static final String PLACEMENTS_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement[]";
    private static final String PLACEMENT_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement";
    private static final String PATCH_INDEX_TYPE = "patchIndex";

    private DoomTextureDefinitionPersistence()
    {
    }

    /**
    Whether the textures follow each other with the given sizes of records
    @param ends the offset of each texture but the first one and, optionally, the end of the last one
    */
    private static boolean hasSizes(ArrayList<Integer> ends, int firstOffset, int textureSize, int patchSize)
    {
        int offset = firstOffset;
        for ( int i = 0; i < ends.size(); i++ ) {
            final int patchesSize = ends.get(i) - offset - textureSize;
            if ( patchesSize < 0 || patchesSize % patchSize != 0 ) {
                return false;
            }
            offset = ends.get(i);
        }
        return true;
    }

    /**
    Whether the records of the textures have the sizes of Strife; those of Doom are taken when both ones fit
    */
    private static boolean isStrife(ArrayList<Integer> offsets, int length)
    {
        if ( offsets.isEmpty() ) {
            return false;
        }
        ArrayList<Integer> ends = new ArrayList<Integer>();
        for ( int i = 1; i < offsets.size(); i++ ) {
            ends.add(offsets.get(i));
        }
        final int first = offsets.get(0);
        if ( !hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE) ) {
            return false;
        }
        if ( !hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE) ) {
            return true;
        }
        // Both ones fit between the offsets: the end of the last texture, when nothing follows it, tells them apart
        ends.add(length);
        return hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE) &&
            !hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE);
    }

    private static void fail(String message) throws IOException
    {
        throw new IOException("DoomTextureDefinitionPersistence: " + message);
    }

    /**
    The table of PNAMES, field by field; throws IOException for a lump that has not the names that it counts
    */
    public static DoomPatchNames importPatchNames(PersistenceElement in, int length) throws IOException
    {
        if ( length < COUNT_SIZE ) {
            throw new IOException("DoomTextureDefinitionPersistence: the lump has no count of patch names");
        }
        DoomPatchNames patchNames = new DoomPatchNames();
        boolean valid = false;
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(PATCH_NAMES_TYPE, "patchNames");
        try {
            final long patchCount = in.readUInt32LE();
            valid = patchCount <= (length - COUNT_SIZE) / DoomPatchNames.NAME_SIZE;
            if ( valid ) {
                /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
                PersistenceLabel namesLabelRef = in.startLabel(NAMES_TYPE, "names");
                for ( long i = 0; i < patchCount; i++ ) {
                    final String patchName = in.readFixedSizeAsciiString(DoomPatchNames.NAME_SIZE);
                    patchNames.add(patchName);
                }
                in.endLabel(namesLabelRef);
            }
        }
        catch ( IOException e ) {
            throw new IOException("DoomTextureDefinitionPersistence: can not read the lump", e);
        }
        finally {
            in.endLabel(labelRef);
        }
        if ( !valid ) {
            throw new IOException("DoomTextureDefinitionPersistence: the count of patch names is not valid");
        }
        return patchNames;
    }

    /**
    The textures of a lump, field by field
    @param patchNames the table of PNAMES, which gives the names of the patches
    */
    public static ArrayList<DoomTextureDefinition> importTextureDefinitions(PersistenceElement in, int length,
                                                                          DoomPatchNames patchNames)
        throws IOException
    {
        if ( length < COUNT_SIZE ) {
            fail("the lump has no count of textures");
        }
        final long start = in.position();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel labelRef = in.startLabel(TEXTURES_TYPE, "textureDefinitions");
        try {
            final int textureCount = in.readInt32LE();
            if ( textureCount < 0 || textureCount > (length - COUNT_SIZE) / OFFSET_SIZE ) {
                fail("the count of textures is not valid");
            }
            ArrayList<Integer> offsets = new ArrayList<Integer>();
            /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
            PersistenceLabel offsetsLabelRef = in.startLabel(OFFSETS_TYPE, "offsets");
            try {
                for ( int i = 0; i < textureCount; i++ ) {
                    final int offset = in.readInt32LE();
                    offsets.add(offset);
                }
            }
            finally {
                in.endLabel(offsetsLabelRef);
            }
            return importTextures(in, start, length, offsets, patchNames);
        }
        finally {
            in.endLabel(labelRef);
        }
    }

    /**
    @param start the position of the lump in the element
    @param offsets the position of each texture in the lump
    */
    private static ArrayList<DoomTextureDefinition> importTextures(PersistenceElement in, long start, int length,
                                                                   ArrayList<Integer> offsets,
                                                                   DoomPatchNames patchNames) throws IOException
    {
        final boolean strife = isStrife(offsets, length);
        final int textureSize = strife ? STRIFE_TEXTURE_SIZE : DOOM_TEXTURE_SIZE;
        ArrayList<DoomTextureDefinition> textures = new ArrayList<DoomTextureDefinition>();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel texturesLabelRef = in.startLabel(TEXTURES_TYPE, "textures");
        try {
            for ( int i = 0; i < offsets.size(); i++ ) {
                final int offset = offsets.get(i);
                if ( offset < 0 || offset > length - textureSize ) {
                    fail("a texture is out of the lump");
                }
                if ( in.position() != start + offset ) {
                    in.seek(start + offset);
                }
                /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
                PersistenceLabel textureLabelRef = in.startLabel(TEXTURE_TYPE, "texture");
                try {
                    textures.add(importTexture(in, length - offset - textureSize, strife, patchNames));
                }
                finally {
                    in.endLabel(textureLabelRef);
                }
            }
        }
        finally {
            in.endLabel(texturesLabelRef);
        }
        return textures;
    }

    /**
    @param room the bytes of the lump after the fields of the texture, where its patches are
    */
    private static DoomTextureDefinition importTexture(PersistenceElement in, int room, boolean strife,
                                                       DoomPatchNames patchNames) throws IOException
    {
        final String name = in.readFixedSizeAsciiString(TEXTURE_NAME_SIZE);
        final int masked = in.readInt32LE();
        final int width = in.readInt16LE();
        final int height = in.readInt16LE();
        if ( !strife ) {
            final int columnDirectory = in.readInt32LE();
        }
        final int patchCount = in.readInt16LE();
        if ( patchCount > room / (strife ? STRIFE_PATCH_SIZE : DOOM_PATCH_SIZE) ) {
            fail("a texture has patches out of the lump");
        }
        return new DoomTextureDefinition(name, width, height, importPlacements(in, patchCount, strife, patchNames));
    }

    /**
    The patches of a texture. Each one is read here, inside its label, whose text is its name and its place
    */
    private static ArrayList<DoomPatchPlacement> importPlacements(PersistenceElement in, int patchCount,
                                                                  boolean strife, DoomPatchNames patchNames)
        throws IOException
    {
        ArrayList<DoomPatchPlacement> patches = new ArrayList<DoomPatchPlacement>();
        /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
        PersistenceLabel patchesLabelRef = in.startLabel(PLACEMENTS_TYPE, "patches");
        try {
            for ( int i = 0; i < patchCount; i++ ) {
                /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`.
                PersistenceLabel patchLabelRef = in.startLabel(PLACEMENT_TYPE, "patch");
                try {
                    final int originX = in.readInt16LE();
                    final int originY = in.readInt16LE();
                    /// BORROW: label owned by the persistence element `in`; valid until its
                    /// `endLabel`.
                    PersistenceLabel indexLabelRef = in.startLabel(PATCH_INDEX_TYPE, "patchIndex");
                    final int patchIndex = in.readInt16LE();
                    if ( patchIndex < 0 || patchIndex >= patchNames.getCount() ) {
                        fail("a texture refers to a patch that PNAMES has not");
                    }
                    final String name = patchNames.getName(patchIndex);
                    indexLabelRef.setText(patchIndex + ": " + name);
                    in.endLabel(indexLabelRef);
                    if ( !strife ) {
                        final int stepDirection = in.readInt16LE();
                        final int colorMap = in.readInt16LE();
                    }
                    patchLabelRef.setText(name + " at (" + originX + ", " + originY + ")");
                    patches.add(new DoomPatchPlacement(name, originX, originY, patchIndex));
                }
                finally {
                    in.endLabel(patchLabelRef);
                }
            }
        }
        finally {
            in.endLabel(patchesLabelRef);
        }
        return patches;
    }
}
