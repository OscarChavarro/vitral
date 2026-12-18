package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.DoomLumpKinds;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomPictureAnimationRange;
import vsdk.toolkit.media.doom.DoomTextureDefinition;
import vsdk.toolkit.media.doom.DoomTextureLump;

/**
Reads, from the element that holds a whole WAD file, a texture seen as its lump (DoomTextureLump): a flat or a patch of
the walls, as DoomLumpKinds tells them by their markers, with the frames of the animation of the engine it takes part
in (DoomPictureAnimationRange). The frames of an animation of the flats are the lumps from its first to its last flat
in the order of the directory, as DoomMapMediaPersistence takes them; those of an animation of the walls are the wall
textures from its first to its last in the order of TEXTURE1 and TEXTURE2, and a patch takes part in it when one of
them has it: its frames are then the patches at the same place of each of those textures, the last lump of each name,
as the engine finds a patch. A lump that is not a flat or a patch of the walls, or that can not be read, throws
IOException.
*/
public final class DoomTextureLumpPersistence
{
    private DoomTextureLumpPersistence()
    {
    }

    private static int seekLump(PersistenceElement wad, WadDirectory directory, int lump) throws IOException
    {
        try {
            wad.seek(directory.getLump(lump).getPosition());
        }
        catch ( IOException e ) {
            throw new IOException("DoomTextureLumpPersistence: can not seek the lump " +
                directory.getLump(lump).getName(), e);
        }
        return directory.getLump(lump).getSize();
    }

    /**
    The picture of a lump of a kind; an empty one for a lump that is not there
    */
    private static DoomPicture importPicture(PersistenceElement wad, WadDirectory directory, int lump, boolean flat)
        throws IOException
    {
        if ( lump < 0 ) {
            return new DoomPicture();
        }
        final int size = seekLump(wad, directory, lump);
        return flat ? DoomPicturePersistence.importFlat(wad, size) : DoomPicturePersistence.importPicture(wad, size);
    }

    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the index of the lump in the directory
    */
    public static DoomTextureLump importTextureLump(PersistenceElement wad, WadDirectory directory, int lump)
        throws IOException
    {
        final ArrayList<Integer> kinds = DoomLumpKinds.classify(directory);
        final int kind = lump >= 0 && lump < kinds.size() ? kinds.get(lump) : DoomLumpKinds.MARKER;
        if ( kind == DoomLumpKinds.FLAT ) {
            return importFlat(wad, directory, kinds, lump);
        }
        if ( kind == DoomLumpKinds.WALL_PATCH ) {
            return importWallPatch(wad, directory, lump);
        }
        throw new IOException("DoomTextureLumpPersistence: lump " + lump + " is not a flat or a patch of the walls");
    }

    private static DoomTextureLump importFlat(PersistenceElement wad, WadDirectory directory,
                                              ArrayList<Integer> kinds, int lump) throws IOException
    {
        final String name = directory.getLump(lump).getName();
        final HashMap<String, Integer> flatIndex = DoomMapMediaPersistence.indexFlats(directory);
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        final DoomPictureAnimationRange[] ranges = DoomPictureAnimationRange.values();
        for ( int r = 0; r < ranges.length; r++ ) {
            final DoomPictureAnimationRange range = ranges[r];
            final int first = flatIndex.getOrDefault(range.getFirstName(), -1);
            final int last = flatIndex.getOrDefault(range.getLastName(), -1);
            if ( !range.isFlat() || first < 0 || last <= first || lump < first || lump > last ) {
                continue;
            }
            int own = 0;
            for ( int i = first; i <= last; i++ ) {
                if ( kinds.get(i) != DoomLumpKinds.FLAT ) {
                    continue;
                }
                if ( i == lump ) {
                    own = frames.size();
                }
                names.add(directory.getLump(i).getName());
                frames.add(importPicture(wad, directory, i, true));
            }
            return new DoomTextureLump(name, DoomTextureLump.FLAT, directory.getLump(lump).getSize(), range.name(),
                names, new ArrayList<String>(), frames, own);
        }
        names.add(name);
        frames.add(importPicture(wad, directory, lump, true));
        return new DoomTextureLump(name, DoomTextureLump.FLAT, directory.getLump(lump).getSize(), "", names,
            new ArrayList<String>(), frames, 0);
    }

    private static DoomTextureLump importWallPatch(PersistenceElement wad, WadDirectory directory, int lump)
        throws IOException
    {
        final String name = directory.getLump(lump).getName();
        final ArrayList<DoomTextureDefinition> definitions = DoomMapMediaPersistence.importDefinitions(wad, directory);
        HashMap<String, Integer> places = new HashMap<String, Integer>();
        for ( int i = 0; i < definitions.size(); i++ ) {
            final String definitionName = definitions.get(i).getName().toUpperCase();
            if ( !places.containsKey(definitionName) ) {
                places.put(definitionName, i);
            }
        }
        final DoomPictureAnimationRange[] ranges = DoomPictureAnimationRange.values();
        for ( int r = 0; r < ranges.length; r++ ) {
            final DoomPictureAnimationRange range = ranges[r];
            final int first = places.getOrDefault(range.getFirstName(), -1);
            final int last = places.getOrDefault(range.getLastName(), -1);
            if ( range.isFlat() || first < 0 || last <= first ) {
                continue;
            }
            for ( int i = first; i <= last; i++ ) {
                final ArrayList<DoomPatchPlacement> patches = definitions.get(i).getPatches();
                for ( int p = 0; p < patches.size(); p++ ) {
                    if ( patches.get(p).getPatchName().equalsIgnoreCase(name) ) {
                        return importWallAnimation(wad, directory, lump, range, definitions, first, last, i - first,
                            p);
                    }
                }
            }
        }
        ArrayList<String> names = new ArrayList<String>();
        names.add(name);
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        frames.add(importPicture(wad, directory, lump, false));
        return new DoomTextureLump(name, DoomTextureLump.WALL_PATCH, directory.getLump(lump).getSize(), "", names,
            new ArrayList<String>(), frames, 0);
    }

    /**
    A patch of the walls with the patches at its place in each wall texture of an animation
    @param own the frame of the texture that has the patch
    @param place the place of the patch among the patches of that texture
    */
    private static DoomTextureLump importWallAnimation(PersistenceElement wad, WadDirectory directory, int lump,
                                                       DoomPictureAnimationRange range,
                                                       ArrayList<DoomTextureDefinition> definitions, int first,
                                                       int last, int own, int place) throws IOException
    {
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<String> textures = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        for ( int i = first; i <= last; i++ ) {
            final ArrayList<DoomPatchPlacement> patches = definitions.get(i).getPatches();
            final String patchName = place < patches.size() ? patches.get(place).getPatchName() : "";
            names.add(patchName);
            textures.add(definitions.get(i).getName());
            final int frameLump = i - first == own ? lump :
                patchName.isEmpty() ? -1 : directory.findLump(patchName);
            frames.add(importPicture(wad, directory, frameLump, false));
        }
        return new DoomTextureLump(directory.getLump(lump).getName(), DoomTextureLump.WALL_PATCH,
            directory.getLump(lump).getSize(), range.name(), names, textures, frames, own);
    }
}
