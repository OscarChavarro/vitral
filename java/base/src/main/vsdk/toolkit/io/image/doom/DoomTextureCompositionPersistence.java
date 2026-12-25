package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomPatchNames;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.media.doom.DoomTextureDefinition;

/**
Reads, from the element that holds a whole WAD file, one wall texture with
the picture of each of its patches (DoomTextureComposition): its definition
in TEXTURE1 or TEXTURE2, the names of PNAMES and the lumps of the patches,
the last one of each name, as the engine finds them. A patch that is used
more than once is read once. A texture that the WAD has not, or a lump that
can not be read, throws IOException.
*/
public final class DoomTextureCompositionPersistence
{
    private DoomTextureCompositionPersistence()
    {
    }

    private static int seekLump(PersistenceElement wad, WadDirectory directory, String name) throws IOException
    {
        final int lump = directory.findLump(name);
        if ( lump < 0 ) {
            throw new IOException("DoomTextureCompositionPersistence: the WAD has no lump " + name);
        }
        wad.seek(directory.getLump(lump).getPosition());
        return directory.getLump(lump).getSize();
    }

    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the lump of the definition, "TEXTURE1" or "TEXTURE2"
    @param texture the place of the texture in that lump
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomTextureComposition importComposition(PersistenceElement wad, WadDirectory directory,
                                                           String lump, int texture) throws IOException
    {
        final int namesSize = seekLump(wad, directory, "PNAMES");
        final DoomPatchNames patchNames = DoomTextureDefinitionPersistence.importPatchNames(wad, namesSize);
        final int texturesSize = seekLump(wad, directory, lump);
        final ArrayList<DoomTextureDefinition> definitions =
            DoomTextureDefinitionPersistence.importTextureDefinitions(wad, texturesSize, patchNames);
        if ( texture < 0 || texture >= definitions.size() ) {
            throw new IOException("DoomTextureCompositionPersistence: " + lump + " has no texture " + texture);
        }
        final DoomTextureDefinition definition = definitions.get(texture);
        HashMap<String, DoomPicture> read = new HashMap<String, DoomPicture>();
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        for ( int p = 0; p < definition.getPatches().size(); p++ ) {
            final String name = definition.getPatches().get(p).getPatchName().toUpperCase();
            if ( !read.containsKey(name) ) {
                read.put(name, directory.findLump(name) < 0 ? new DoomPicture() :
                    DoomPicturePersistence.importPicture(wad, seekLump(wad, directory, name)));
            }
            pictures.add(read.get(name));
        }
        return new DoomTextureComposition(lump, texture, definition, pictures);
    }
}
