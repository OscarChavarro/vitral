package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomPictureAnimationRange;
import vsdk.toolkit.media.doom.DoomTextureLump;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Places a DoomTextureLump in the HUD of a viewport, over what the viewport shows:

- MINI: its picture at its own size (a texel is a pixel), in the upper right corner, under the white lines that tell
  its name, its kind, its size in pixels and in bytes and, when it is animated, its frame in its animation;
- ANIMATION: only when it is animated, its animation under MINI, in the same column, at its own size, playing from the
  picture of the lump as the engine does, under the lines that tell the animation and the frame shown;
- BIG: the same picture, enlarged by the largest whole factor that fits in the room at the left of that column (the
  upper left corner stays free for what the viewport writes there), with that factor under it.

The pictures and the lines of the column are aligned at its right side. A sprite also has a cyan cross at its origin
in BIG and in ANIMATION (the point of the thing on the floor, where the offsets of the picture put it), and the frames
of its animation are placed by their origins, which stays still, as the engine places them over the thing.

An adapter draws the pictures as textured rectangles, without interpolation, at calculateRectangle (the frame of
ANIMATION is the one of getFrameAt of the lump), and then the list of paint: the white frame of each picture and the
labels over black.
*/
public final class DoomTextureLumpPainter
{
    public static final int MINI = 0;
    public static final int BIG = 1;
    public static final int ANIMATION = 2;
    /** The distance from the pictures and the labels to the sides of the viewport, in pixels */
    public static final int MARGIN = 24;
    /** The distance between the columns of the corners and the enlarged picture, in pixels */
    public static final int GAP = 24;
    public static final int FONT_SIZE = 18;
    public static final int LINE_HEIGHT = 26;
    public static final double FRAME_WIDTH = 2.0;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);
    private static final ColorRgb CYAN = new ColorRgb(0.0, 1.0, 1.0);
    /** Half the length of the arms of the cross at the origin of a sprite, in pixels */
    public static final double ORIGIN_ARM = 8.0;

    private DoomTextureLumpPainter()
    {
    }

    /**
    The lines over the picture at its own size, such as "NUKAGE2", "Type: FLAT", "64 x 64 pixels, 4096 bytes" and
    "Frame 2 of 3 of the animation NUKAGE"; for a sprite, such as "TROOA2A8", "Type: SPRITE",
    "41 x 57 pixels, 1432 bytes", "Sprite TROO, frame A, angle 2 and angle 8 mirrored", "Offsets: left 19, top 52" and
    "Frame 1 of 21 of TROO from the angle 2"; for a picture of the HUD, the GUI or the font, such as
    "STFST01", "Type: HUD", "24 x 29 pixels, 808 bytes" and "Offsets: left -5, top -2", which the game takes from the
    place where it draws it
    */
    public static ArrayList<String> getLabels(DoomTextureLump texture)
    {
        ArrayList<String> labels = new ArrayList<String>();
        labels.add(texture.getName());
        labels.add("Type: " + texture.getKindName());
        labels.add(texture.getWidth() + " x " + texture.getHeight() + " pixels, " + texture.getByteSize() + " bytes");
        if ( texture.getKind() == DoomTextureLump.SPRITE ) {
            addSpriteLabels(labels, texture);
            return labels;
        }
        final int kind = texture.getKind();
        if ( kind == DoomTextureLump.HUD || kind == DoomTextureLump.GUI || kind == DoomTextureLump.FONT ) {
            labels.add(getOffsetsLabel(texture));
        }
        if ( texture.isAnimated() ) {
            labels.add("Frame " + (texture.getOwnFrame() + 1) + " of " + texture.getFrameCount() +
                " of the animation " + texture.getAnimationName());
            final String wallTexture = texture.getFrameTexture(texture.getOwnFrame());
            if ( !wallTexture.isEmpty() ) {
                labels.add("Patch of the wall texture " + wallTexture);
            }
        }
        return labels;
    }

    private static String getOffsetsLabel(DoomTextureLump texture)
    {
        final DoomPicture picture = texture.getPicture();
        return "Offsets: left " + picture.getLeftOffset() + ", top " + picture.getTopOffset();
    }

    /**
    The lines of a sprite after its size
    */
    private static void addSpriteLabels(ArrayList<String> labels, DoomTextureLump texture)
    {
        final String name = texture.getName();
        if ( texture.getAnimationName().isEmpty() ) {
            labels.add(getOffsetsLabel(texture));
            return;
        }
        final String angle = name.charAt(5) == '0' ? "every angle" : "angle " + name.charAt(5);
        final String mirror = name.length() < 8 ? "" :
            (name.charAt(6) == name.charAt(4) ? "" : "frame " + name.charAt(6) + ", ") + "angle " + name.charAt(7) +
            " mirrored";
        labels.add("Sprite " + texture.getAnimationName() + ", frame " + name.charAt(4) + ", " + angle +
            (mirror.isEmpty() ? "" : " and " + mirror));
        labels.add(getOffsetsLabel(texture));
        if ( texture.isAnimated() ) {
            labels.add("Frame " + (texture.getOwnFrame() + 1) + " of " + texture.getFrameCount() + " of " +
                texture.getAnimationName() + " from the angle " + texture.getAngle());
        }
    }

    /**
    The lines over a frame of the animation, such as "Animation NUKAGE: 3 frames of 8 tics" and "Frame 3: NUKAGE3"
    (and "of SLADRIP3", the wall texture of the frame, for a patch); for a sprite, such as
    "Sprite TROO from the angle 2: 21 frames of 8 tics" and "Frame C: TROOC2C8" (and " mirrored")
    @param frame the frame shown
    */
    public static ArrayList<String> getAnimationLabels(DoomTextureLump texture, int frame)
    {
        ArrayList<String> labels = new ArrayList<String>();
        if ( texture.getKind() == DoomTextureLump.SPRITE ) {
            labels.add("Sprite " + texture.getAnimationName() + " from the angle " + texture.getAngle() + ": " +
                texture.getFrameCount() + " frames of " + DoomPictureAnimationRange.TICS_PER_FRAME + " tics");
            labels.add("Frame " + texture.getFrameLetter(frame) + ": " + texture.getFrameName(frame) +
                (texture.isFrameMirrored(frame) ? " mirrored" : ""));
            return labels;
        }
        labels.add("Animation " + texture.getAnimationName() + ": " + texture.getFrameCount() + " frames of " +
            DoomPictureAnimationRange.TICS_PER_FRAME + " tics");
        final String wallTexture = texture.getFrameTexture(frame);
        labels.add("Frame " + (frame + 1) + ": " + texture.getFrameName(frame) +
            (wallTexture.isEmpty() ? "" : " of " + wallTexture));
        return labels;
    }

    /**
    The label under the enlarged picture, such as "Scale 12:1"
    */
    public static String getScaleLabel(int scale)
    {
        return "Scale " + scale + ":1";
    }

    private static double widestLabel(ArrayList<String> labels, InputGizmo2DPainter.TextMeasurer measurer)
    {
        double width = 0.0;
        for ( int i = 0; i < labels.size(); i++ ) {
            width = Math.max(width, measurer.getTextWidth(labels.get(i), FONT_SIZE));
        }
        return width;
    }

    /**
    The width of MINI and its lines: the picture at its own size or its widest line
    */
    private static int getMiniWidth(DoomTextureLump texture, InputGizmo2DPainter.TextMeasurer measurer)
    {
        return (int)Math.ceil(Math.max(texture.getWidth(), widestLabel(getLabels(texture), measurer)));
    }

    /**
    The width of ANIMATION and its lines: its widest frame or line, over all the frames, so that it does not change
    while the animation plays; 0 without an animation
    */
    private static int getAnimationWidth(DoomTextureLump texture, InputGizmo2DPainter.TextMeasurer measurer)
    {
        if ( !texture.isAnimated() ) {
            return 0;
        }
        double width = texture.getKind() == DoomTextureLump.SPRITE ? getSpriteBounds(texture)[2] : 0.0;
        for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
            width = Math.max(width, Math.max(texture.getFrame(frame).getWidth(),
                widestLabel(getAnimationLabels(texture, frame), measurer)));
        }
        return (int)Math.ceil(width);
    }

    /**
    The box of all the frames of a sprite placed by their origins: the distance from its left side to the origin and
    from its top to the origin, its width and its height
    */
    private static int[] getSpriteBounds(DoomTextureLump texture)
    {
        int left = 0;
        int right = 0;
        int top = 0;
        int bottom = 0;
        for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
            final DoomPicture picture = texture.getFrame(frame);
            left = Math.max(left, picture.getLeftOffset());
            right = Math.max(right, picture.getWidth() - picture.getLeftOffset());
            top = Math.max(top, picture.getTopOffset());
            bottom = Math.max(bottom, picture.getHeight() - picture.getTopOffset());
        }
        return new int[] { left, top, left + right, top + bottom };
    }

    /**
    The width of the column at the right: MINI and ANIMATION with their lines
    */
    private static int getColumnWidth(DoomTextureLump texture, InputGizmo2DPainter.TextMeasurer measurer)
    {
        return Math.max(getMiniWidth(texture, measurer), getAnimationWidth(texture, measurer));
    }

    /**
    The top of the lines of ANIMATION, under MINI
    */
    private static int getAnimationTop(DoomTextureLump texture)
    {
        return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
    }

    /**
    The whole factor that the enlarged picture has: the largest one that fits in the room at the left of the column, at
    least 1
    */
    public static int getScale(DoomTextureLump texture, int viewportWidth, int viewportHeight,
                               InputGizmo2DPainter.TextMeasurer measurer)
    {
        final int[] room = getRoom(texture, viewportWidth, viewportHeight, measurer);
        if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
            return 1;
        }
        final int scale = (int)Math.floor(Math.min((double)(room[2] - room[0]) / texture.getWidth(),
            (double)(room[3] - room[1]) / texture.getHeight()));
        return Math.max(1, scale);
    }

    /**
    The room of the enlarged picture: left, top, right and bottom, in pixels from the upper left corner of the viewport
    */
    private static int[] getRoom(DoomTextureLump texture, int viewportWidth, int viewportHeight,
                                 InputGizmo2DPainter.TextMeasurer measurer)
    {
        final int left = MARGIN;
        final int right = viewportWidth - MARGIN - getColumnWidth(texture, measurer) - GAP;
        final int bottom = viewportHeight - MARGIN - LINE_HEIGHT;
        return new int[] { left, MARGIN, Math.max(left, right), Math.max(MARGIN, bottom) };
    }

    /**
    The place of a picture in the viewport: left, top, right and bottom, in whole pixels from its upper left corner
    @param image MINI, BIG or ANIMATION
    @param tic the tic of the animation, from 0
    */
    public static int[] calculateRectangle(DoomTextureLump texture, int image, long tic, int viewportWidth,
                                           int viewportHeight, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final int width = texture.getWidth();
        final int height = texture.getHeight();
        final int right = viewportWidth - MARGIN;
        if ( image == MINI ) {
            final int top = MARGIN + getLabels(texture).size() * LINE_HEIGHT;
            return new int[] { right - width, top, right, top + height };
        }
        if ( image == ANIMATION && texture.getKind() == DoomTextureLump.SPRITE ) {
            final DoomPicture picture = texture.getFrame(texture.getFrameAt(tic));
            final int[] origin = getAnimationOrigin(texture, viewportWidth);
            final int left = origin[0] - picture.getLeftOffset();
            final int top = origin[1] - picture.getTopOffset();
            return new int[] { left, top, left + picture.getWidth(), top + picture.getHeight() };
        }
        if ( image == ANIMATION ) {
            final int frameWidth = texture.getFrame(texture.getFrameAt(tic)).getWidth();
            final int frameHeight = texture.getFrame(texture.getFrameAt(tic)).getHeight();
            final int top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
            return new int[] { right - frameWidth, top, right, top + frameHeight };
        }
        final int[] room = getRoom(texture, viewportWidth, viewportHeight, measurer);
        final int scale = getScale(texture, viewportWidth, viewportHeight, measurer);
        final int left = (int)Math.round(room[0] + Math.max(0, room[2] - room[0] - scale * width) / 2.0);
        final int top = (int)Math.round(room[1] + Math.max(0, room[3] - room[1] - scale * height) / 2.0);
        return new int[] { left, top, left + scale * width, top + scale * height };
    }

    /**
    The origin of the frames of the animation of a sprite in the viewport, so that the box of all its frames is at the
    right side of the column, under the lines of ANIMATION
    */
    private static int[] getAnimationOrigin(DoomTextureLump texture, int viewportWidth)
    {
        final int[] bounds = getSpriteBounds(texture);
        final int right = viewportWidth - MARGIN;
        return new int[] { right - bounds[2] + bounds[0], getAnimationTop(texture) + 2 * LINE_HEIGHT + bounds[1] };
    }

    /**
    Adds a cyan cross at a point
    */
    private static void addOrigin(Gizmo2DDrawList out, double x, double y)
    {
        out.addOverlayLine(x - ORIGIN_ARM, y, x + ORIGIN_ARM, y, CYAN, FRAME_WIDTH);
        out.addOverlayLine(x, y - ORIGIN_ARM, x, y + ORIGIN_ARM, CYAN, FRAME_WIDTH);
    }

    /**
    Adds a line of text over black, at its left or right side
    */
    private static void addLabel(Gizmo2DDrawList out, String text, double x, double top, boolean alignRight,
                                 InputGizmo2DPainter.TextMeasurer measurer)
    {
        final double width = measurer.getTextWidth(text, FONT_SIZE);
        final double left = alignRight ? x - width : x;
        out.addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, BLACK);
        out.addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, WHITE, FONT_SIZE,
            Gizmo2DDrawList.Alignment.CENTER);
    }

    /**
    Adds a white frame just outside a rectangle
    */
    private static void addFrame(Gizmo2DDrawList out, int[] r)
    {
        final double d = FRAME_WIDTH / 2.0;
        out.addOverlayLine(r[0] - d, r[1] - d, r[2] + d, r[1] - d, WHITE, FRAME_WIDTH);
        out.addOverlayLine(r[2] + d, r[1] - d, r[2] + d, r[3] + d, WHITE, FRAME_WIDTH);
        out.addOverlayLine(r[2] + d, r[3] + d, r[0] - d, r[3] + d, WHITE, FRAME_WIDTH);
        out.addOverlayLine(r[0] - d, r[3] + d, r[0] - d, r[1] - d, WHITE, FRAME_WIDTH);
    }

    /**
    Adds the frames of the pictures and the labels
    @param tic the tic of the animation, from 0
    @param measurer measures the text as the backend draws it, to put it over black
    */
    public static void paint(Gizmo2DDrawList out, DoomTextureLump texture, long tic, int viewportWidth,
                             int viewportHeight, InputGizmo2DPainter.TextMeasurer measurer)
    {
        final ArrayList<String> labels = getLabels(texture);
        for ( int i = 0; i < labels.size(); i++ ) {
            addLabel(out, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, true, measurer);
        }
        if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
            return;
        }
        addFrame(out, calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurer));
        final int[] big = calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurer);
        addFrame(out, big);
        final String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurer));
        final double scaleWidth = measurer.getTextWidth(scaleLabel, FONT_SIZE);
        addLabel(out, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, false, measurer);
        final boolean sprite = texture.getKind() == DoomTextureLump.SPRITE;
        if ( sprite ) {
            final int scale = getScale(texture, viewportWidth, viewportHeight, measurer);
            addOrigin(out, big[0] + scale * texture.getPicture().getLeftOffset(),
                big[1] + scale * texture.getPicture().getTopOffset());
        }
        if ( !texture.isAnimated() ) {
            return;
        }
        final int frame = texture.getFrameAt(tic);
        final ArrayList<String> animationLabels = getAnimationLabels(texture, frame);
        final int animationTop = getAnimationTop(texture);
        for ( int i = 0; i < animationLabels.size(); i++ ) {
            addLabel(out, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, true,
                measurer);
        }
        if ( texture.getFrame(frame).getWidth() > 0 ) {
            addFrame(out, calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurer));
        }
        if ( sprite ) {
            final int[] origin = getAnimationOrigin(texture, viewportWidth);
            addOrigin(out, origin[0], origin[1]);
        }
    }
}
