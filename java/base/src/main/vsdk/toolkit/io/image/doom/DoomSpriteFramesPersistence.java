package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Locale;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomSpriteFrames;

/**
Reads, from the element that holds a whole WAD file, the frames of some sprites (DoomSpriteFrames): the pictures
between S_START and S_END (or SS_START and SS_END) whose names start with the name of one of the sprites. As in the
engine, the last lump of a name counts. A lump that can not be read throws IOException.
*/
public final class DoomSpriteFramesPersistence
{
    private DoomSpriteFramesPersistence()
    {
    }

    /**
    The frames of the sprites of the names (4 letters each: PISG)
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomSpriteFrames importSpriteFrames(PersistenceElement wad, WadDirectory directory,
                                                      ArrayList<String> sprites) throws IOException
    {
        ArrayList<String> names = new ArrayList<String>();
        ArrayList<Integer> lumps = new ArrayList<Integer>();
        boolean inside = false;
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            final String name = directory.getLump(i).getName().toUpperCase(Locale.ROOT);
            if ( name.equals("S_START") || name.equals("SS_START") ) {
                inside = true;
                continue;
            }
            if ( name.equals("S_END") || name.equals("SS_END") ) {
                inside = false;
                continue;
            }
            boolean wanted = false;
            for ( int k = 0; inside && !wanted && k < sprites.size(); k++ ) {
                wanted = name.startsWith(sprites.get(k).toUpperCase(Locale.ROOT));
            }
            if ( !wanted ) {
                continue;
            }
            // The last lump of a name
            int known = -1;
            for ( int k = 0; k < names.size() && known < 0; k++ ) {
                known = names.get(k).equals(name) ? k : -1;
            }
            if ( known < 0 ) {
                names.add(name);
                lumps.add(i);
            }
            else {
                lumps.set(known, i);
            }
        }
        ArrayList<DoomPicture> pictures = new ArrayList<DoomPicture>();
        for ( int k = 0; k < lumps.size(); k++ ) {
            final WadLump lump = directory.getLump(lumps.get(k));
            try {
                wad.seek(lump.getPosition());
            }
            catch ( IOException e ) {
                throw new IOException("DoomSpriteFramesPersistence: can not seek the lump " + lump.getName(), e);
            }
            pictures.add(DoomPicturePersistence.importPicture(wad, lump.getSize()));
        }
        return new DoomSpriteFrames(names, pictures);
    }
}
