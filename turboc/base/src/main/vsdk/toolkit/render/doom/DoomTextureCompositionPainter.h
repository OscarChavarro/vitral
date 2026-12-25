#ifndef __DOOM_TEXTURE_COMP_PAINTER__
#define __DOOM_TEXTURE_COMP_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomTextureComposition;
class DoomTextureCompositionLayout;
class Gizmo2DDrawList;

/**
Paints how a wall texture is made of its patches (DoomTextureComposition), over what the viewport shows: the composed
texture with each patch inside a frame of a color of its own and with its number, and the patches taken apart, each
one inside a frame of the same color, under its number, its name, its index in PNAMES and the texel where it goes. In
the column of the upper right corner, the name of the texture, its size, its number of patches and the lump that
defines it, and the lines of the selected patch, which has white and wider frames.

An adapter draws the pictures as textured rectangles, without interpolation, where DoomTextureCompositionLayout places
them, and then the list of paint.

C++ port of Java's `vsdk.toolkit.render.doom.DoomTextureCompositionPainter`.
*/
class DoomTextureCompositionPainter {
public:
    static const double FRAME_WIDTH;
    static const double SELECTED_FRAME_WIDTH;

    /**
    The color of the frames of a patch
    */
    static ColorRgb getPatchColor(long patch);

    /**
    The lines of the texture, such as "STARTAN3", "Type: WALL TEXTURE", "128 x 128 pixels, 2 patches" and
    "TEXTURE1, texture[101]"
    */
    static ArrayList<String> getLabels(const DoomTextureComposition& composition);

    /**
    The lines of the selected patch, such as "patch[1]: SW11_2", "PNAMES[103] at (48, 40)" and "32 x 64 pixels"
    */
    static ArrayList<String> getPatchLabels(const DoomTextureComposition& composition, long patch);

    /**
    The lines over a patch taken apart, such as "1: SW11_2" and "PNAMES[103] at (48, 40)", or only "1"
    */
    static ArrayList<String> getTileLabels(const DoomTextureComposition& composition, long patch,
                                           BOOLEAN detailed);

    /**
    The line under the texture, such as "Scale 3:1", or "Scale 3:1, patches 1:2" when they have another one
    */
    static String getScaleLabel(const DoomTextureCompositionLayout& layout);

    /**
    Adds the frames of the pictures and the labels
    @param layout the places of the pictures in the viewport
    @param selectedPatch the patch to highlight, or -1 for none
    @param measurerRef measures the text as the backend draws it, to put it over black
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call; never deleted here.
    static void paint(Gizmo2DDrawList* outRef, const DoomTextureComposition& composition,
                      const DoomTextureCompositionLayout& layout, long selectedPatch, int viewportWidth,
                      const InputGizmo2DPainter::TextMeasurer* measurerRef);

private:
    DoomTextureCompositionPainter();

    static String getPlaceLabel(const DoomTextureComposition& composition, long patch);

    /**
    Adds a line of text over black, from its left side
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call; never deleted here.
    static void addLabel(Gizmo2DDrawList* outRef, const String& text, double left, double top,
                         const ColorRgb& color, int fontSize, int lineHeight,
                         const InputGizmo2DPainter::TextMeasurer* measurerRef);

    /**
    Adds lines of text at the right side of the viewport
    @return the top of the line after them
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call; never deleted here.
    static double addColumn(Gizmo2DDrawList* outRef, const ArrayList<String>& labels, double top,
                            const ColorRgb& color, int viewportWidth,
                            const InputGizmo2DPainter::TextMeasurer* measurerRef);

    /**
    Adds a frame around a rectangle
    @param distance from the rectangle to the middle of the lines of the frame, negative for a frame inside it
    */
    /// BORROW: `outRef`, `rRef`: valid during the call; never deleted here.
    static void addFrame(Gizmo2DDrawList* outRef, const long rRef[4], double distance, const ColorRgb& color, double width);

    /**
    @param rectangles the left, top, right and bottom of each one, one after the other
    */
    /// BORROW: `rRef`: valid during the call; never deleted here.
    static BOOLEAN overlaps(const ArrayList<long>& rectangles, const long rRef[4]);

    /**
    Adds the number of each patch in the upper left corner of its frame, at the right of the numbers that are there,
    when the frame has room for it
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call; never deleted here.
    static void addNumbers(Gizmo2DDrawList* outRef, const DoomTextureComposition& composition,
                           const DoomTextureCompositionLayout& layout, long selectedPatch,
                           const InputGizmo2DPainter::TextMeasurer* measurerRef);
};

#endif
