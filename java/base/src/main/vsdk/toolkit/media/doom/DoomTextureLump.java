package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
A texture of a WAD file of the Doom engine seen as its lump: a flat (a lump between F_START and F_END) or a patch of the
walls (a lump between P_START and P_END, a piece of the wall textures that TEXTURE1 and TEXTURE2 put together), with
its name, its size in bytes and its picture. When it takes part in an animation of the engine
(DoomPictureAnimationRange), it also has the pictures of all the frames of the animation, in their order, and the place
of its own among them: a flat is a frame of the animations of the flats, and a patch is the patch at the same place of
each wall texture of an animation of the walls (WALL57_2 of SLADRIP1, WALL57_3 of SLADRIP2, WALL57_4 of SLADRIP3).

A sprite (a lump between S_START and S_END) is named by its sprite, its frame and its angle (TROOA2: the sprite TROO,
frame A, seen from the angle 2; angle 0 for every angle), and maybe by a second frame and angle that the engine draws
with the same picture mirrored (TROOA2A8: the frame A from the angle 8). Its frames are those of its sprite seen from
its angle (the angle 1, from the front, for a lump of angle 0), in the order of their letters, each one the lump that
the engine draws from that angle (the one of angle 0, or the one of that angle, mirrored when it is the second of its
name), so that they go through all the poses of the thing as it would be seen from there.

A picture of the HUD (a lump whose name starts with ST: the status bar, its digits, keys and faces), a picture of the
GUI (M_ for the menus, WI for the screens between two maps, END for the ones of the end of the game, AMMNUM for the
small digits, BRDR for the border of the view, and the title and the other screens, as DoomLumpKinds names them) and a
character of the font of the messages (STCFN and its code in ASCII) have only themselves: which one is shown, and when,
is in the code of the game.
*/
public class DoomTextureLump
{
    public static final int FLAT = 0;
    public static final int WALL_PATCH = 1;
    public static final int SPRITE = 2;
    public static final int HUD = 3;
    public static final int GUI = 4;
    public static final int FONT = 5;

    private final String name;
    private final int kind;
    private final int byteSize;
    private final String animationName;
    private final ArrayList<String> frameNames;
    private final ArrayList<String> frameTextures;
    private final ArrayList<DoomPicture> frames;
    private final int ownFrame;
    private final int angle;
    private final ArrayList<Boolean> frameMirrored;

    /**
    @param inName the name of the lump
    @param inKind FLAT, WALL_PATCH, HUD, GUI or FONT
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
        this(inName, inKind, inByteSize, inAnimationName, inFrameNames, inFrameTextures, inFrames, inOwnFrame, 0,
            new ArrayList<Boolean>());
    }

    /**
    @param inName the name of the lump
    @param inKind FLAT, WALL_PATCH, SPRITE, HUD, GUI or FONT
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRange.name()), the name of the sprite (TROO)
    for a sprite, or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames, already mirrored where inFrameMirrored says so
    @param inOwnFrame the frame of the lump itself
    @param inAngle the angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    @param inFrameMirrored whether the picture of each frame of a sprite is its lump mirrored; empty otherwise
    */
    public DoomTextureLump(String inName, int inKind, int inByteSize, String inAnimationName,
                           ArrayList<String> inFrameNames, ArrayList<String> inFrameTextures,
                           ArrayList<DoomPicture> inFrames, int inOwnFrame, int inAngle,
                           ArrayList<Boolean> inFrameMirrored)
    {
        name = inName;
        kind = inKind;
        byteSize = inByteSize;
        animationName = inAnimationName;
        frameNames = new ArrayList<String>(inFrameNames);
        frameTextures = new ArrayList<String>(inFrameTextures);
        frames = new ArrayList<DoomPicture>(inFrames);
        ownFrame = inOwnFrame;
        angle = inAngle;
        frameMirrored = new ArrayList<Boolean>(inFrameMirrored);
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
    The kind as the HUD tells it: "FLAT", "WALL PATCH", "SPRITE", "HUD", "GUI" or "FONT"
    */
    public String getKindName()
    {
        return kind == FLAT ? "FLAT" : kind == WALL_PATCH ? "WALL PATCH" : kind == SPRITE ? "SPRITE" :
            kind == HUD ? "HUD" : kind == GUI ? "GUI" : "FONT";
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
    The angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    */
    public int getAngle()
    {
        return angle;
    }

    /**
    Whether the picture of a frame of a sprite is its lump mirrored (TROOA2A8 seen from the angle 8)
    */
    public boolean isFrameMirrored(int frame)
    {
        return frame < frameMirrored.size() && frameMirrored.get(frame);
    }

    /**
    The letter of the frame of a sprite (A for TROOA2A8, or for TROOA2A8 mirrored), or "" for a flat, a patch or a
    lump whose name does not tell it
    */
    public String getFrameLetter(int frame)
    {
        final String frameName = frameNames.get(frame);
        final int place = isFrameMirrored(frame) ? 6 : 4;
        return kind == SPRITE && frameName.length() > place ? frameName.substring(place, place + 1) : "";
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
