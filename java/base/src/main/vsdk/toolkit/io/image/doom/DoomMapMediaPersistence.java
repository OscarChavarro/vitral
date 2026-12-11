package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;

import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureDefinition;

/**
Reads, from the element that holds a whole WAD file, the images that a map
shows (DoomMapMedia): the palette (PLAYPAL), the wall textures its sides
name, composed from their patches (PNAMES, TEXTURE1, TEXTURE2), the flats
its sectors name (lumps between F_START and F_END, or FF_START and FF_END),
but the flat of the sky, that is not drawn, and the sky texture of the map.
The textures that the map may show later (the other texture of each of its
switches) are given apart.
As in the engine, the first definition of a texture counts, and a patch is
the last lump of its name. A lump that can not be read throws
IOException.
*/
public final class DoomMapMediaPersistence
{
    private DoomMapMediaPersistence()
    {
    }

    private static void seekLump(PersistenceElement wad, WadLump lump) throws IOException
    {
        try {
            wad.seek(lump.getPosition());
        }
        catch ( IOException e ) {
            throw new IOException("DoomMapMediaPersistence: can not seek the lump " + lump.getName(), e);
        }
    }

    /**
    Adds the name, once, when it names something
    */
    private static void addName(ArrayList<String> names, String name)
    {
        if ( name.isEmpty() || name.equals("-") ) {
            return;
        }
        for ( int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(name) ) {
                return;
            }
        }
        names.add(name);
    }

    /**
    The definitions of TEXTURE1 and then of TEXTURE2, when the WAD has them
    */
    private static ArrayList<DoomTextureDefinition> importDefinitions(PersistenceElement wad,
                                                                      WadDirectory directory) throws IOException
    {
        ArrayList<DoomTextureDefinition> definitions = new ArrayList<DoomTextureDefinition>();
        final int pnames = directory.findLump("PNAMES");
        if ( pnames < 0 ) {
            return definitions;
        }
        seekLump(wad, directory.getLump(pnames));
        final ArrayList<String> patchNames =
            DoomTextureDefinitionPersistence.importPatchNames(wad, directory.getLump(pnames).getSize());
        final String[] lumps = { "TEXTURE1", "TEXTURE2" };
        for ( int l = 0; l < 2; l++ ) {
            final int index = directory.findLump(lumps[l]);
            if ( index < 0 ) {
                continue;
            }
            seekLump(wad, directory.getLump(index));
            final ArrayList<DoomTextureDefinition> some =
                DoomTextureDefinitionPersistence.importTextureDefinitions(wad, directory.getLump(index).getSize(),
                    patchNames);
            for ( int i = 0; i < some.size(); i++ ) {
                definitions.add(some.get(i));
            }
        }
        return definitions;
    }

    /**
    The texture of the name, composed from its patches; empty when it is not defined
    */
    private static DoomPicture importTexture(PersistenceElement wad, WadDirectory directory,
                                             ArrayList<DoomTextureDefinition> definitions, String name)
        throws IOException
    {
        for ( int i = 0; i < definitions.size(); i++ ) {
            final DoomTextureDefinition definition = definitions.get(i);
            if ( !definition.getName().equalsIgnoreCase(name) ) {
                continue;
            }
            ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
            for ( int p = 0; p < definition.getPatches().size(); p++ ) {
                final int lump = directory.findLump(definition.getPatches().get(p).getPatchName());
                if ( lump < 0 ) {
                    pictures.add(new DoomPicture());
                    continue;
                }
                seekLump(wad, directory.getLump(lump));
                pictures.add(DoomPicturePersistence.importPicture(wad, directory.getLump(lump).getSize()));
            }
            return definition.compose(pictures);
        }
        return new DoomPicture();
    }

    /**
    The index of the last lump of each name, in upper case, between the markers of the flats: the flats of the
    directory, found in one pass
    */
    public static HashMap<String, Integer> indexFlats(WadDirectory directory)
    {
        HashMap<String, Integer> flats = new HashMap<String, Integer>();
        boolean inside = false;
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final String lumpName = directory.getLump(i).getName();
            if ( lumpName.equalsIgnoreCase("F_START") || lumpName.equalsIgnoreCase("FF_START") ) {
                inside = true;
            }
            else if ( lumpName.equalsIgnoreCase("F_END") || lumpName.equalsIgnoreCase("FF_END") ) {
                inside = false;
            }
            else if ( inside ) {
                flats.put(lumpName.toUpperCase(), i);
            }
        }
        return flats;
    }

    /**
    The media of the map
    */
    public static DoomMapMedia importMedia(PersistenceElement wad, WadDirectory directory, DoomMap map)
        throws IOException
    {
        return importMedia(wad, directory, map, new ArrayList<String>());
    }

    /**
    The same, with the textures of the sides and the other textures given
    */
    public static DoomMapMedia importMedia(PersistenceElement wad, WadDirectory directory, DoomMap map,
                                           ArrayList<String> otherTextureNames) throws IOException
    {
        final int playpal = directory.findLump("PLAYPAL");
        if ( playpal < 0 ) {
            throw new IOException("DoomMapMediaPersistence: the WAD has no PLAYPAL");
        }
        seekLump(wad, directory.getLump(playpal));
        RGBColorPalette palette = DoomPalettePersistence.importPalette(wad, directory.getLump(playpal).getSize());
        ArrayList<String> textureNames = new ArrayList<String>();
        for ( int i = 0; i < map.getLineSides().size(); i++ ) {
            final DoomLineSide side = map.getLineSides().get(i);
            addName(textureNames, side.getUpperTexture());
            addName(textureNames, side.getMiddleTexture());
            addName(textureNames, side.getLowerTexture());
        }
        for ( int i = 0; i < otherTextureNames.size(); i++ ) {
            addName(textureNames, otherTextureNames.get(i));
        }
        final ArrayList<DoomTextureDefinition> definitions = importDefinitions(wad, directory);
        ArrayList<DoomPicture> textures = new ArrayList<DoomPicture>();
        for ( int i = 0; i < textureNames.size(); i++ ) {
            textures.add(importTexture(wad, directory, definitions, textureNames.get(i)));
        }
        ArrayList<String> flatNames = new ArrayList<String>();
        for ( int i = 0; i < map.getSectors().size(); i++ ) {
            addName(flatNames, map.getSectors().get(i).getFloorFlat());
            addName(flatNames, map.getSectors().get(i).getCeilingFlat());
        }
        ArrayList<String> drawnFlatNames = new ArrayList<String>();
        for ( int i = 0; i < flatNames.size(); i++ ) {
            if ( !flatNames.get(i).equalsIgnoreCase(map.getSkyBackground().getFlat()) ) {
                drawnFlatNames.add(flatNames.get(i));
            }
        }
        flatNames = drawnFlatNames;
        final HashMap<String, Integer> flatIndex = indexFlats(directory);
        ArrayList<DoomPicture> flats = new ArrayList<DoomPicture>();
        for ( int i = 0; i < flatNames.size(); i++ ) {
            final int lump = flatIndex.getOrDefault(flatNames.get(i).toUpperCase(), -1);
            if ( lump < 0 ) {
                flats.add(new DoomPicture());
                continue;
            }
            seekLump(wad, directory.getLump(lump));
            flats.add(DoomPicturePersistence.importFlat(wad, directory.getLump(lump).getSize()));
        }
        final DoomPicture sky = importTexture(wad, directory, definitions, map.getSkyBackground().getTexture());
        return new DoomMapMedia(palette, textureNames, textures, flatNames, flats, sky);
    }
}
