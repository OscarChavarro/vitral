package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
Pictures of the frames of sprites of a WAD, each one with the name of its lump (the sprite, the frame as a letter
and the rotation: PISGA0), and with its offsets, which place it on the screen or on its thing
*/
public class DoomSpriteFrames
{
    private final ArrayList<String> names;
    private final ArrayList<DoomPicture> pictures;

    public DoomSpriteFrames(ArrayList<String> inNames, ArrayList<DoomPicture> inPictures)
    {
        names = new ArrayList<String>(inNames);
        pictures = new ArrayList<DoomPicture>(inPictures);
    }

    public int getCount()
    {
        return names.size();
    }

    public String getName(int frame)
    {
        return names.get(frame);
    }

    public DoomPicture getPicture(int frame)
    {
        return pictures.get(frame);
    }

    /**
    The frame of a lump name, without case, or -1
    */
    public int find(String name)
    {
        for ( int i = 0; i < getCount(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(name) ) {
                return i;
            }
        }
        return -1;
    }
}
