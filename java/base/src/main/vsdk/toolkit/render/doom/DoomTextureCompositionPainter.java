package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.PastelColors;
import vsdk.toolkit.media.doom.DoomPatchPlacement;
import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.media.doom.DoomTextureDefinition;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
Paints how a wall texture is made of its patches (DoomTextureComposition), over what the viewport shows: the composed
texture with each patch inside a frame of a color of its own and with its number, and the patches taken apart, each
one inside a frame of the same color, under its number, its name, its index in PNAMES and the texel where it goes. In
the column of the upper right corner, the name of the texture, its size, its number of patches and the lump that
defines it, and the lines of the selected patch, which has white and wider frames.

An adapter draws the pictures as textured rectangles, without interpolation, where DoomTextureCompositionLayout places
them, and then the list of paint.
*/
public final class DoomTextureCompositionPainter
{
    public static final double FRAME_WIDTH = 3.0;
    public static final double SELECTED_FRAME_WIDTH = 6.0;
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb BLACK = new ColorRgb(0.0, 0.0, 0.0);

    private DoomTextureCompositionPainter()
    {
    }

    /**
    The color of the frames of a patch
    */
    public static ColorRgb getPatchColor(int patch)
    {
        return PastelColors.colorOf(0.0, patch);
    }

    /**
    The lines of the texture, such as "STARTAN3", "Type: WALL TEXTURE", "128 x 128 pixels, 2 patches" and
    "TEXTURE1, texture[101]"
    */
    public static ArrayList<String> getLabels(DoomTextureComposition composition)
    {
        final DoomTextureDefinition definition = composition.getDefinition();
        final int count = composition.getPatchCount();
        ArrayList<String> labels = new ArrayList<String>();
        labels.add(definition.getName());
        labels.add("Type: WALL TEXTURE");
        labels.add(definition.getWidth() + " x " + definition.getHeight() + " pixels, " + count +
            (count == 1 ? " patch" : " patches"));
        labels.add(composition.getLump() + ", texture[" + composition.getIndex() + "]");
        return labels;
    }

    /**
    The lines of the selected patch, such as "patch[1]: SW11_2", "PNAMES[103] at (48, 40)" and "32 x 64 pixels"
    */
    public static ArrayList<String> getPatchLabels(DoomTextureComposition composition, int patch)
    {
        final DoomPicture picture = composition.getPatchPicture(patch);
        ArrayList<String> labels = new ArrayList<String>();
        labels.add("patch[" + patch + "]: " + composition.getPlacement(patch).getPatchName());
        labels.add(getPlaceLabel(composition, patch));
        labels.add(picture.isEmpty() ? "not in the WAD" :
            picture.getWidth() + " x " + picture.getHeight() + " pixels");
        return labels;
    }

    private static String getPlaceLabel(DoomTextureComposition composition, int patch)
    {
        final DoomPatchPlacement placement = composition.getPlacement(patch);
        return "PNAMES[" + placement.getPatchIndex() + "] at (" + placement.getOriginX() + ", " +
            placement.getOriginY() + ")";
    }

    /**
    The lines over a patch taken apart, such as "1: SW11_2" and "PNAMES[103] at (48, 40)", or only "1"
    */
    public static ArrayList<String> getTileLabels(DoomTextureComposition composition, int patch, boolean detailed)
    {
        ArrayList<String> labels = new ArrayList<String>();
        if ( !detailed ) {
            labels.add("" + patch);
            return labels;
        }
        labels.add(patch + ": " + composition.getPlacement(patch).getPatchName());
        labels.add(getPlaceLabel(composition, patch));
        return labels;
    }

    /**
    The line under the texture, such as "Scale 3:1", or "Scale 3:1, patches 1:2" when they have another one
    */
    public static String getScaleLabel(DoomTextureCompositionLayout layout)
    {
        final double patchScale = layout.getPatchScale();
        final String label = "Scale " + layout.getTextureScale() + ":1";
        if ( patchScale == layout.getTextureScale() ) {
            return label;
        }
        return label + ", patches " +
            (patchScale < 1.0 ? "1:" + (int)Math.round(1.0 / patchScale) : (int)patchScale + ":1");
    }

    /**
    Adds a line of text over black, from its left side
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    private static void addLabel(Gizmo2DDrawList outRef, String text, double left, double top, ColorRgb color,
                                 int fontSize, int lineHeight, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final double width = measurerRef.getTextWidth(text, fontSize);
        outRef.addOverlayRectangle(left - 3.0, top + 1.0, width + 6.0, lineHeight - 2.0, BLACK);
        outRef.addOverlayLabel(left + width / 2.0, top + lineHeight / 2.0, text, color, fontSize,
            Gizmo2DDrawList.Alignment.CENTER);
    }

    /**
    Adds lines of text at the right side of the viewport
    @return the top of the line after them
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    private static double addColumn(Gizmo2DDrawList outRef, ArrayList<String> labels, double top, ColorRgb color,
                                    int viewportWidth, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final int fontSize = DoomTextureLumpPainter.FONT_SIZE;
        final int lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        double lineTop = top;
        for ( int i = 0; i < labels.size(); i++ ) {
            final double width = measurerRef.getTextWidth(labels.get(i), fontSize);
            addLabel(outRef, labels.get(i), viewportWidth - DoomTextureLumpPainter.MARGIN - width, lineTop, color,
                fontSize, lineHeight, measurerRef);
            lineTop += lineHeight;
        }
        return lineTop;
    }

    /**
    Adds a frame around a rectangle
    @param distance from the rectangle to the middle of the lines of the frame, negative for a frame inside it
    */
    /// BORROW: `outRef`, `rRef`: valid during the call.
    private static void addFrame(Gizmo2DDrawList outRef, int[] rRef, double distance, ColorRgb color, double width)
    {
        final double left = rRef[0] - distance;
        final double top = rRef[1] - distance;
        final double right = rRef[2] + distance;
        final double bottom = rRef[3] + distance;
        final double corner = width / 2.0;
        outRef.addOverlayLine(left - corner, top, right + corner, top, color, width);
        outRef.addOverlayLine(right, top, right, bottom, color, width);
        outRef.addOverlayLine(right + corner, bottom, left - corner, bottom, color, width);
        outRef.addOverlayLine(left, bottom, left, top, color, width);
    }

    /// BORROW: `rRef`: valid during the call.
    private static boolean overlaps(ArrayList<int[]> rectangles, int[] rRef)
    {
        for ( int i = 0; i < rectangles.size(); i++ ) {
            final int[] other = rectangles.get(i);
            if ( rRef[0] < other[2] && other[0] < rRef[2] && rRef[1] < other[3] && other[1] < rRef[3] ) {
                return true;
            }
        }
        return false;
    }

    /**
    Adds the number of each patch in the upper left corner of its frame, at the right of the numbers that are there,
    when the frame has room for it
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    private static void addNumbers(Gizmo2DDrawList outRef, DoomTextureComposition composition,
                                   DoomTextureCompositionLayout layout, int selectedPatch,
                                   InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final int fontSize = DoomTextureCompositionLayout.TILE_FONT_SIZE;
        final int lineHeight = DoomTextureCompositionLayout.TILE_LINE_HEIGHT;
        ArrayList<int[]> numbers = new ArrayList<int[]>();
        for ( int p = 0; p < composition.getPatchCount(); p++ ) {
            final int[] frame = layout.getPatchFrame(p);
            if ( frame == null ) {
                continue;
            }
            final int width = measurerRef.getTextWidth("" + p, fontSize) + 6;
            int[] number = { frame[0] + 3, frame[1] + 3, frame[0] + 3 + width, frame[1] + 3 + lineHeight };
            while ( number[2] <= frame[2] && overlaps(numbers, number) ) {
                number = new int[] { number[0] + width, number[1], number[2] + width, number[3] };
            }
            if ( number[2] <= frame[2] && number[3] <= frame[3] ) {
                numbers.add(number);
                addLabel(outRef, "" + p, number[0] + 3.0, number[1], p == selectedPatch ? WHITE : getPatchColor(p),
                    fontSize, lineHeight, measurerRef);
            }
        }
    }

    /**
    Adds the frames of the pictures and the labels
    @param layout the places of the pictures in the viewport
    @param selectedPatch the patch to highlight, or -1 for none
    @param measurerRef measures the text as the backend draws it, to put it over black
    */
    /// BORROW: `outRef`, `measurerRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, DoomTextureComposition composition,
                             DoomTextureCompositionLayout layout, int selectedPatch, int viewportWidth,
                             InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final int fontSize = DoomTextureLumpPainter.FONT_SIZE;
        final int lineHeight = DoomTextureLumpPainter.LINE_HEIGHT;
        final boolean selected = selectedPatch >= 0 && selectedPatch < composition.getPatchCount();
        final double top =
            addColumn(outRef, getLabels(composition), DoomTextureLumpPainter.MARGIN, WHITE, viewportWidth, measurerRef);
        if ( selected ) {
            addColumn(outRef, getPatchLabels(composition, selectedPatch), top + lineHeight / 2.0,
                getPatchColor(selectedPatch), viewportWidth, measurerRef);
        }

        final int[] texture = layout.getTextureRectangle();
        final String scale = getScaleLabel(layout);
        addFrame(outRef, texture, FRAME_WIDTH / 2.0, WHITE, FRAME_WIDTH);
        addLabel(outRef, scale, (texture[0] + texture[2] - measurerRef.getTextWidth(scale, fontSize)) / 2.0,
            texture[3] + 4.0, WHITE, fontSize, lineHeight, measurerRef);
        for ( int p = 0; p < composition.getPatchCount(); p++ ) {
            final int[] frame = layout.getPatchFrame(p);
            if ( frame != null ) {
                addFrame(outRef, frame, -FRAME_WIDTH / 2.0, getPatchColor(p), FRAME_WIDTH);
            }
            final int[] tile = layout.getPatchRectangle(p);
            final ArrayList<String> lines = getTileLabels(composition, p, layout.isDetailed());
            final int tileLine = DoomTextureCompositionLayout.TILE_LINE_HEIGHT;
            for ( int i = 0; i < lines.size(); i++ ) {
                addLabel(outRef, lines.get(i), tile[0], tile[1] - 3.0 - (lines.size() - i) * tileLine,
                    p == selectedPatch ? WHITE : getPatchColor(p), DoomTextureCompositionLayout.TILE_FONT_SIZE,
                    tileLine, measurerRef);
            }
            if ( tile[2] > tile[0] && p != selectedPatch ) {
                addFrame(outRef, tile, FRAME_WIDTH / 2.0, getPatchColor(p), FRAME_WIDTH);
            }
        }
        if ( selected ) {
            final int[] frame = layout.getPatchFrame(selectedPatch);
            if ( frame != null ) {
                addFrame(outRef, frame, -SELECTED_FRAME_WIDTH / 2.0, WHITE, SELECTED_FRAME_WIDTH);
            }
            final int[] tile = layout.getPatchRectangle(selectedPatch);
            if ( tile[2] > tile[0] ) {
                addFrame(outRef, tile, SELECTED_FRAME_WIDTH / 2.0, WHITE, SELECTED_FRAME_WIDTH);
            }
        }
        addNumbers(outRef, composition, layout, selectedPatch, measurerRef);
    }
}
