#ifndef __DOOM_TEXTURE_COMP_LAYOUT__
#define __DOOM_TEXTURE_COMP_LAYOUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomTextureComposition;

/**
The places of a DoomTextureComposition in the HUD of a viewport: at the right, the column of its labels
(DoomTextureCompositionPainter); at the left of it, the composed texture and its patches taken apart, in rows, beside
the texture or under it, whichever gives the larger pictures. Each patch has over it the lines that tell which one it
is.

The patches have the largest whole factor with which all of them fit with their lines, and the texture that one or a
larger one when there is room. With so many patches that they do not fit with their lines at the size of their texels,
their lines are only their number, and after that they are reduced.

All the rectangles are left, top, right and bottom, in whole pixels from the upper left corner of the viewport.

C++ port of Java's `vsdk.toolkit.render.doom.DoomTextureCompositionLayout`.
C++ port notes: the composition is not owned, and it must live as long as its layout; the rectangles are given in a
parameter, where Java returns them.
*/
class DoomTextureCompositionLayout {
private:
    enum { SMALLEST_FRACTION = 8 };

    /// BORROW: composition of the caller; must outlive this layout; never deleted here.
    const DoomTextureComposition* compositionRef;
    long columnWidth;
    ArrayList<double> lineWidths;
    ArrayList<double> numberWidths;
    long roomWidth;
    long roomHeight;
    long texture[4];
    /// The left, top, right and bottom of each patch, one after the other
    ArrayList<long> tiles;
    long textureScale;
    double patchScale;
    BOOLEAN detailed;
    BOOLEAN beside;
    // The size of the rows of patches of the last call to arrange
    long rowsWidth;
    long rowsHeight;

    /// BORROW: `measurerRef`: valid during the call; never deleted here.
    static double widestOf(const ArrayList<String>& labels, int fontSize,
                           const InputGizmo2DPainter::TextMeasurer* measurerRef);

    void chooseScales();

    /**
    Takes the scales when the pictures fit with them, with the larger texture that the patches leave room for
    */
    BOOLEAN choose(long scale, double ofPatches, BOOLEAN withLines, long largest);

    BOOLEAN fits(long scale, double ofPatches, BOOLEAN withLines, BOOLEAN atTheSide);

    /**
    Puts the pictures of the patches in rows, from the upper left corner of the rows
    @return whether each patch is as narrow as the rows
    */
    BOOLEAN arrange(long width, double scale, BOOLEAN withLines);

public:
    enum { TILE_FONT_SIZE = 14 };
    enum { TILE_LINE_HEIGHT = 20 };
    /** The distance between the pictures of the patches, in pixels */
    enum { TILE_GAP = 14 };

    /**
    @param inComposition the texture to place
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param measurerRef measures the text as the backend draws it
    */
    /// BORROW: `measurerRef`: valid during the call; never deleted here.
    DoomTextureCompositionLayout(const DoomTextureComposition& inComposition, int viewportWidth, int viewportHeight,
                                 const InputGizmo2DPainter::TextMeasurer* measurerRef);

    /** @return the width of the column of the labels, with the lines of any patch */
    long getColumnWidth() const;

    long getTextureScale() const;

    /** @return the factor of the patches taken apart, below 1 when they are reduced */
    double getPatchScale() const;

    /** @return whether the lines of each patch tell its name and its place, or only its number */
    BOOLEAN isDetailed() const;

    /// BORROW: `outRectangleRef`: valid during the call; never deleted here.
    void getTextureRectangle(long outRectangleRef[4]) const;

    /** Gives the picture of a patch taken apart */
    /// BORROW: `outRectangleRef`: valid during the call; never deleted here.
    void getPatchRectangle(long patch, long outRectangleRef[4]) const;

    /**
    Gives the patch inside the texture, cut to it
    @return FALSE when it is out of the texture, where Java gives null
    */
    /// BORROW: `outRectangleRef`: valid during the call; never deleted here.
    BOOLEAN getPatchFrame(long patch, long outRectangleRef[4]) const;
};

inline long DoomTextureCompositionLayout::getColumnWidth() const
{
    return columnWidth;
}

inline long DoomTextureCompositionLayout::getTextureScale() const
{
    return textureScale;
}

inline double DoomTextureCompositionLayout::getPatchScale() const
{
    return patchScale;
}

inline BOOLEAN DoomTextureCompositionLayout::isDetailed() const
{
    return detailed;
}

#endif
