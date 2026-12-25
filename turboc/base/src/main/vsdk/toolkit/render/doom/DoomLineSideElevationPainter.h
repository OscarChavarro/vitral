#ifndef __DOOM_LINE_SIDE_ELEV_PAINTER__
#define __DOOM_LINE_SIDE_ELEV_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomLineSideElevation;
class DoomLineSideElevationPart;
class Gizmo2DDrawList;

/**
Places a DoomLineSideElevation in the HUD of a viewport: the wall of an oriented edge seen from the front, in the upper
right corner, with the proportions of the map. It is WIDTH_FRACTION of the viewport wide, or less for a wall so high that
it would be higher than HEIGHT_FRACTION of the viewport.

An adapter draws, in this order: the list of paintBackground (black where the wall opens to the sector behind, and gray
where a texture is missing), each part that has an image as a textured rectangle (calculateRectangle and
calculateTextureCoordinates), and the list of paintFrame (the yellow frame of the edge, over it its name and its size in
map units, the names of the textures at its left, each one at the middle of the height of its part, and OPENING inside a
side with no part of a wall, where only the sector behind is seen).

C++ port of Java's `vsdk.toolkit.render.doom.DoomLineSideElevationPainter`.
C++ port note: the arrays that the Java methods return are output parameters.
*/
class DoomLineSideElevationPainter {
public:
    static const double WIDTH_FRACTION;
    static const double HEIGHT_FRACTION;
    /// The distance from the frame to the sides of the viewport, in pixels
    enum { MARGIN = 24 };
    static const double FRAME_WIDTH;
    enum { FONT_SIZE = 20 };
    /// The room for the name over the frame, in pixels
    enum { NAME_HEIGHT = 32 };
    /// The distance from the names of the textures to the frame, in pixels
    enum { NAME_GAP = 10 };
    /// The least distance between the names of two textures, in pixels
    enum { NAME_STEP = 26 };
    /// BORROW: string constant; never deleted.
    static const char* const OPENING;

private:
    DoomLineSideElevationPainter();

    /**
    Adds the names of the textures of the parts that are seen, at the left of
    the frame and over black
    */
    /// BORROW: `outRef`, `heightsRef`, `measurerRef`: valid during the call; never deleted here.
    static void paintTextureNames(
        Gizmo2DDrawList* outRef, const DoomLineSideElevation& elevation,
        double left, const double heightsRef[3],
        const InputGizmo2DPainter::TextMeasurer* measurerRef);

public:
    /**
    The pixels of a map unit
    */
    static double getScale(const DoomLineSideElevation& elevation,
                           int viewportWidth, int viewportHeight);

    /**
    The left side of the frame, in pixels from the left of the viewport
    @param scale the pixels of a map unit (getScale)
    */
    static double getLeft(const DoomLineSideElevation& elevation,
                          int viewportWidth, double scale);

    /**
    The place of a part in the viewport
    @param outRectangleRef receives left, top, right and bottom, in pixels from
    the upper left corner of the viewport
    */
    /// BORROW: `outRectangleRef`: valid during the call; never deleted here.
    static void calculateRectangle(const DoomLineSideElevation& elevation,
                                   const DoomLineSideElevationPart& part,
                                   int viewportWidth, int viewportHeight,
                                   double outRectangleRef[4]);

    /**
    The texture coordinates of a part, for an image of width x height texels
    that repeats and whose rows go up from 0, as those of VITRAL
    @param tic the tic of the animation, from 0, which moves the parts that
    scroll
    @param outCoordinatesRef receives those at the left, top, right and bottom
    */
    /// BORROW: `outCoordinatesRef`: valid during the call; never deleted here.
    static void calculateTextureCoordinates(
        const DoomLineSideElevationPart& part, int width, int height, long tic,
        double outCoordinatesRef[4]);

    /**
    Adds what is behind the images of the parts
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintBackground(Gizmo2DDrawList* outRef,
                                const DoomLineSideElevation& elevation,
                                int viewportWidth, int viewportHeight);

    /**
    Adds the frame of the wall, with its name and its size over it
    @param measurerRef measures the text as the backend draws it, to keep it in
    the viewport
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call; never deleted here.
    static void paintFrame(Gizmo2DDrawList* outRef,
                           const DoomLineSideElevation& elevation,
                           int viewportWidth, int viewportHeight,
                           const InputGizmo2DPainter::TextMeasurer* measurerRef);

    /**
    The heights of the names of the textures of the upper, the middle and the
    lower part, in pixels from the top of the viewport: the middle of each
    part, or lower when the name before it is nearer than NAME_STEP; NaN for a
    part that is not seen
    */
    /// BORROW: `outHeightsRef`: valid during the call; never deleted here.
    static void calculateTextureNameHeights(
        const DoomLineSideElevation& elevation, double scale,
        double outHeightsRef[3]);

    /**
    The name of the side and its size in map units, such as
    "sideDef[483]  64 x 72"
    */
    static String getName(const DoomLineSideElevation& elevation);
};

#endif
