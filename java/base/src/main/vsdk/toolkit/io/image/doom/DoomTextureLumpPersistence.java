package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;
import java.util.TreeMap;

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
as the engine finds a patch. A sprite has the frames of its sprite seen from its angle (DoomTextureLump): for each
letter of the sprite, the lump of angle 0 or the one of that angle, the last one in the directory when a name is
repeated, as the engine replaces a sprite; a picture that is the second of its name (TROOA2A8 from the angle 8) is
mirrored, with its left offset taken from its right side. A picture of the HUD or the GUI and a
character of the font of the messages have only themselves. A lump that is none of these, or that can not be read,
throws IOException.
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
    /// OWN (return): new object; the caller holds it.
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
        if ( kind == DoomLumpKinds.SPRITE ) {
            return importSprite(wad, directory, kinds, lump);
        }
        if ( kind == DoomLumpKinds.HUD_PICTURE ) {
            return importStillTexture(wad, directory, lump, DoomTextureLump.HUD);
        }
        if ( kind == DoomLumpKinds.GUI_PICTURE ) {
            return importStillTexture(wad, directory, lump, DoomTextureLump.GUI);
        }
        if ( kind == DoomLumpKinds.FONT_PICTURE ) {
            return importStillTexture(wad, directory, lump, DoomTextureLump.FONT);
        }
        throw new IOException("DoomTextureLumpPersistence: lump " + lump +
            " is not a picture of a texture, a sprite, the HUD, the GUI or a font");
    }

    /**
    A texture without an animation: its only frame is the picture of the lump
    @param kind the kind of the DoomTextureLump
    */
    /// OWN (return): new object; the caller holds it.
    private static DoomTextureLump importStillTexture(PersistenceElement wad, WadDirectory directory, int lump,
                                                      int kind) throws IOException
    {
        final String name = directory.getLump(lump).getName();
        ArrayList<String> names = new ArrayList<String>();
        names.add(name);
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        frames.add(importPicture(wad, directory, lump, kind == DoomTextureLump.FLAT));
        return new DoomTextureLump(name, kind, directory.getLump(lump).getSize(), "", names,
            new ArrayList<String>(), frames, 0);
    }

    /// OWN (return): new object; the caller holds it.
    private static DoomTextureLump importFlat(PersistenceElement wad, WadDirectory directory,
                                              ArrayList<Integer> kinds, int lump) throws IOException
    {
        final String name = directory.getLump(lump).getName();
        final HashMap<String, Integer> flatIndex = DoomMapMediaPersistence.indexFlats(directory);
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        /// BORROW: result of `DoomPictureAnimationRange.values`; valid in this method.
        final DoomPictureAnimationRange[] rangesRef = DoomPictureAnimationRange.values();
        for ( int r = 0; r < rangesRef.length; r++ ) {
            final DoomPictureAnimationRange range = rangesRef[r];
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
        return importStillTexture(wad, directory, lump, DoomTextureLump.FLAT);
    }

    /// OWN (return): new object; the caller holds it.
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
        /// BORROW: result of `DoomPictureAnimationRange.values`; valid in this method.
        final DoomPictureAnimationRange[] rangesRef = DoomPictureAnimationRange.values();
        for ( int r = 0; r < rangesRef.length; r++ ) {
            final DoomPictureAnimationRange range = rangesRef[r];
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
        return importStillTexture(wad, directory, lump, DoomTextureLump.WALL_PATCH);
    }

    /**
    A patch of the walls with the patches at its place in each wall texture of an animation
    @param own the frame of the texture that has the patch
    @param place the place of the patch among the patches of that texture
    */
    /// OWN (return): new object; the caller holds it.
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

    /**
    The angle of a pair of the name of a sprite (the digit after its letter), or -1 when it is not one
    */
    private static int angleAt(String name, int place)
    {
        if ( name.length() <= place + 1 ) {
            return -1;
        }
        final char digit = name.charAt(place + 1);
        return digit >= '0' && digit <= '8' ? digit - '0' : -1;
    }

    /// OWN (return): new object; the caller holds it.
    private static DoomTextureLump importSprite(PersistenceElement wad, WadDirectory directory,
                                                ArrayList<Integer> kinds, int lump) throws IOException
    {
        final String name = directory.getLump(lump).getName();
        final int ownAngle = angleAt(name, 4);
        if ( name.length() < 6 || ownAngle < 0 ) {
            ArrayList<String> names = new ArrayList<String>();
            names.add(name);
            ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
            frames.add(importPicture(wad, directory, lump, false));
            ArrayList<Boolean> mirrored = new ArrayList<Boolean>();
            mirrored.add(false);
            return new DoomTextureLump(name, DoomTextureLump.SPRITE, directory.getLump(lump).getSize(), "", names,
                new ArrayList<String>(), frames, 0, 0, mirrored);
        }
        final String sprite = name.substring(0, 4);
        final int angle = ownAngle == 0 ? 1 : ownAngle;
        // For each letter, the lump drawn from the angle, and 1 when it is the second picture of its name
        TreeMap<Character, int[]> chosen = new TreeMap<Character, int[]>();
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final String other = directory.getLump(i).getName();
            if ( kinds.get(i) != DoomLumpKinds.SPRITE || other.length() < 6 || !other.startsWith(sprite) ) {
                continue;
            }
            for ( int place = 4; place + 1 < other.length() && place <= 6; place += 2 ) {
                final int otherAngle = angleAt(other, place);
                if ( otherAngle == 0 || otherAngle == angle ) {
                    chosen.put(other.charAt(place), new int[] { i, place == 6 ? 1 : 0 });
                }
            }
        }
        chosen.put(name.charAt(4), new int[] { lump, 0 });
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<DoomPicture> frames = new ArrayList<DoomPicture>();
        ArrayList<Boolean> mirrored = new ArrayList<Boolean>();
        int own = 0;
        for ( Map.Entry<Character, int[]> entry : chosen.entrySet() ) {
            final int frameLump = entry.getValue()[0];
            final boolean mirror = entry.getValue()[1] != 0;
            if ( frameLump == lump && !mirror ) {
                own = frames.size();
            }
            names.add(directory.getLump(frameLump).getName());
            final DoomPicture picture = importPicture(wad, directory, frameLump, false);
            frames.add(mirror ? mirrored(picture) : picture);
            mirrored.add(mirror);
        }
        return new DoomTextureLump(name, DoomTextureLump.SPRITE, directory.getLump(lump).getSize(), sprite, names,
            new ArrayList<String>(), frames, own, angle, mirrored);
    }

    /**
    A picture mirrored from left to right, with its left offset taken from its right side
    */
    private static DoomPicture mirrored(DoomPicture picture)
    {
        final int width = picture.getWidth();
        final int height = picture.getHeight();
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int y = 0; y < height; y++ ) {
            for ( int x = width - 1; x >= 0; x-- ) {
                indexes.add(picture.getIndex(x, y));
                opaque.add(picture.isOpaque(x, y) ? 1 : 0);
            }
        }
        return new DoomPicture(width, height, width - picture.getLeftOffset(), picture.getTopOffset(), indexes,
            opaque);
    }
}
