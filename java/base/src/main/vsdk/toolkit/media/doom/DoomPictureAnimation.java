package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
An animation of the Doom engine: the names of the flats or of the wall textures that take turns, in their order. Every
place of the map that shows one of them shows the next one after some tics, and the first one after the last one, so
that each place starts with the picture it names.
*/
public class DoomPictureAnimation
{
    private final boolean flat;
    private final ArrayList<String> names;
    private final int ticsPerFrame;

    /**
    @param inFlat whether its pictures are flats or wall textures
    @param inNames the names of its frames, at least one
    @param inTicsPerFrame how long each frame is shown, in tics, at least 1
    */
    public DoomPictureAnimation(boolean inFlat, ArrayList<String> inNames, int inTicsPerFrame)
    {
        flat = inFlat;
        names = new ArrayList<String>(inNames);
        ticsPerFrame = inTicsPerFrame;
    }

    public boolean isFlat()
    {
        return flat;
    }

    public ArrayList<String> getNames()
    {
        return names;
    }

    public int getTicsPerFrame()
    {
        return ticsPerFrame;
    }

    /**
    The frame with a name, looked for without case, or -1
    */
    public int indexOf(String name)
    {
        for ( int i = 0; i < names.size(); i++ ) {
            if ( names.get(i).equalsIgnoreCase(name) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    The picture that a place which names one of the frames shows at a tic, from 0; the same name when it is not a frame
    */
    public String getNameAt(String name, int tic)
    {
        final int index = indexOf(name);
        return index < 0 ? name : names.get((index + tic / ticsPerFrame) % names.size());
    }
}
