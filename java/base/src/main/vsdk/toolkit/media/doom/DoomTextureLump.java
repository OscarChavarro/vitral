package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
A texture of a WAD file of the Doom engine seen as its lump: a flat (a lump between F_START and F_END) or a patch of the
walls (a lump between P_START and P_END, a piece of the wall textures that TEXTURE1 and TEXTURE2 put together), with
its name, its size in bytes and its picture. When it takes part in an animation of the engine
(DoomPictureAnimationRange), it also has the pictures of all the frames of the animation, in their order, and the place
of its own among them: a flat is a frame of the animations of the flats, and a patch is the patch at the same place of
each wall texture of an animation of the walls (WALL57_2 of SLADRIP1, WALL57_3 of SLADRIP2, WALL57_4 of SLADRIP3).
*/
public class DoomTextureLump
{
    public static final int FLAT = 0;
    public static final int WALL_PATCH = 1;

    private final String name;
    private final int kind;
    private final int byteSize;
    private final String animationName;
    private final ArrayList<String> frameNames;
    private final ArrayList<String> frameTextures;
    private final ArrayList<DoomPicture> frames;
    private final int ownFrame;

    /**
    @param inName the name of the lump
    @param inKind FLAT or WALL_PATCH
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRange.name()), or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames
    @param inOwnFrame the frame of the lump itself
    */
    public DoomTextureLump(String inName, int inKind, int inByteSize, String inAnimationName,
                           ArrayList<String> inFrameNames, ArrayList<String> inFrameTextures,
                           ArrayList<DoomPicture> inFrames, int inOwnFrame)
    {
        name = inName;
        kind = inKind;
        byteSize = inByteSize;
        animationName = inAnimationName;
        frameNames = new ArrayList<String>(inFrameNames);
        frameTextures = new ArrayList<String>(inFrameTextures);
        frames = new ArrayList<DoomPicture>(inFrames);
        ownFrame = inOwnFrame;
    }

    public String getName()
    {
        return name;
    }

    public int getKind()
    {
        return kind;
    }

    /**
    The kind as the HUD tells it: "FLAT" or "WALL PATCH"
    */
    public String getKindName()
    {
        return kind == FLAT ? "FLAT" : "WALL PATCH";
    }

    public int getByteSize()
    {
        return byteSize;
    }

    /**
    The picture of the lump itself
    */
    public DoomPicture getPicture()
    {
        return ownFrame >= 0 && ownFrame < frames.size() ? frames.get(ownFrame) : new DoomPicture();
    }

    public int getWidth()
    {
        return getPicture().getWidth();
    }

    public int getHeight()
    {
        return getPicture().getHeight();
    }

    /**
    Whether it takes part in an animation of more than one frame
    */
    public boolean isAnimated()
    {
        return !animationName.isEmpty() && frames.size() > 1;
    }

    public String getAnimationName()
    {
        return animationName;
    }

    public int getFrameCount()
    {
        return frames.size();
    }

    public int getOwnFrame()
    {
        return ownFrame;
    }

    public DoomPicture getFrame(int frame)
    {
        return frames.get(frame);
    }

    public String getFrameName(int frame)
    {
        return frameNames.get(frame);
    }

    /**
    The wall texture of a frame, for a patch of an animation of the walls, or ""
    */
    public String getFrameTexture(int frame)
    {
        return frame < frameTextures.size() ? frameTextures.get(frame) : "";
    }

    /**
    The frame shown at a tic of the animation, from 0: the animation starts at the lump itself and goes to the next
    frame every DoomPictureAnimationRange.TICS_PER_FRAME tics, as the engine does in each place that shows the lump
    */
    public int getFrameAt(long tic)
    {
        final int count = frames.size();
        if ( count <= 1 ) {
            return ownFrame;
        }
        final long steps = Math.max(0, tic) / DoomPictureAnimationRange.TICS_PER_FRAME;
        return (int)((ownFrame + steps) % count);
    }
}
