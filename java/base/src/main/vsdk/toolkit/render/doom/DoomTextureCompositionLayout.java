package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.media.doom.DoomPicture;
import vsdk.toolkit.media.doom.DoomTextureComposition;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

/**
The places of a DoomTextureComposition in the HUD of a viewport: at the right, the column of its labels
(DoomTextureCompositionPainter); at the left of it, the composed texture and its patches taken apart, in rows, beside
the texture or under it, whichever gives the larger pictures. Each patch has over it the lines that tell which one it
is.

The patches have the largest whole factor with which all of them fit with their lines, and the texture that one or a
larger one when there is room. With so many patches that they do not fit with their lines at the size of their texels,
their lines are only their number, and after that they are reduced.

All the rectangles are left, top, right and bottom, in whole pixels from the upper left corner of the viewport.
*/
public final class DoomTextureCompositionLayout
{
    public static final int TILE_FONT_SIZE = 14;
    public static final int TILE_LINE_HEIGHT = 20;
    /** The distance between the pictures of the patches, in pixels */
    public static final int TILE_GAP = 14;
    private static final int SMALLEST_FRACTION = 8;

    /// BORROW: composition of the caller; must outlive this layout.
    private final DoomTextureComposition compositionRef;
    private final int columnWidth;
    private final double[] lineWidths;
    private final double[] numberWidths;
    private final int roomWidth;
    private final int roomHeight;
    private final int[] texture;
    private final ArrayList<int[]> tiles;
    private int textureScale;
    private double patchScale;
    private boolean detailed;
    private boolean beside;
    // The size of the rows of patches of the last call to arrange
    private int rowsWidth;
    private int rowsHeight;

    /**
    @param measurerRef measures the text as the backend draws it
    */
    /// BORROW: `measurerRef`: valid during the call.
    public DoomTextureCompositionLayout(DoomTextureComposition composition, int viewportWidth, int viewportHeight,
                                        InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        final int margin = DoomTextureLumpPainter.MARGIN;
        final int count = composition.getPatchCount();
        this.compositionRef = composition;
        double widest = widestOf(DoomTextureCompositionPainter.getLabels(composition),
            DoomTextureLumpPainter.FONT_SIZE, measurerRef);
        lineWidths = new double[count];
        numberWidths = new double[count];
        for ( int p = 0; p < count; p++ ) {
            // The lines of the selected patch are in the column: it does not change of width with the selection
            widest = Math.max(widest, widestOf(DoomTextureCompositionPainter.getPatchLabels(composition, p),
                DoomTextureLumpPainter.FONT_SIZE, measurerRef));
            lineWidths[p] = widestOf(DoomTextureCompositionPainter.getTileLabels(composition, p, true),
                TILE_FONT_SIZE, measurerRef);
            numberWidths[p] = widestOf(DoomTextureCompositionPainter.getTileLabels(composition, p, false),
                TILE_FONT_SIZE, measurerRef);
        }
        columnWidth = (int)Math.ceil(widest);
        roomWidth = Math.max(1, viewportWidth - 2 * margin - columnWidth - DoomTextureLumpPainter.GAP);
        roomHeight = Math.max(1, viewportHeight - 2 * margin);
        tiles = new ArrayList<int[]>();
        chooseScales();

        fits(textureScale, patchScale, detailed, beside);
        final int gap = DoomTextureLumpPainter.GAP;
        final int textureWidth = textureScale * composition.getTexture().getWidth();
        final int textureHeight = textureScale * composition.getTexture().getHeight();
        final int textureBlock = textureHeight + DoomTextureLumpPainter.LINE_HEIGHT;
        final int totalWidth = beside ? textureWidth + gap + rowsWidth : Math.max(textureWidth, rowsWidth);
        final int totalHeight = beside ? Math.max(textureBlock, rowsHeight) : textureBlock + gap + rowsHeight;
        final int left = margin + Math.max(0, roomWidth - totalWidth) / 2;
        final int top = margin + Math.max(0, roomHeight - totalHeight) / 2;
        final int textureLeft = beside ? left : left + (totalWidth - textureWidth) / 2;
        final int textureTop = beside ? top + (totalHeight - textureBlock) / 2 : top;
        texture = new int[] { textureLeft, textureTop, textureLeft + textureWidth, textureTop + textureHeight };
        final int rowsLeft = beside ? left + textureWidth + gap : left + (totalWidth - rowsWidth) / 2;
        final int rowsTop = beside ? top + (totalHeight - rowsHeight) / 2 : top + textureBlock + gap;
        for ( int p = 0; p < count; p++ ) {
            final int[] tile = tiles.get(p);
            tiles.set(p, new int[] { tile[0] + rowsLeft, tile[1] + rowsTop, tile[2] + rowsLeft, tile[3] + rowsTop });
        }
    }

    /// BORROW: `measurerRef`: valid during the call.
    private static double widestOf(ArrayList<String> labels, int fontSize, InputGizmo2DPainter.TextMeasurer measurerRef)
    {
        double width = 0.0;
        for ( int i = 0; i < labels.size(); i++ ) {
            width = Math.max(width, measurerRef.getTextWidth(labels.get(i), fontSize));
        }
        return width;
    }

    private void chooseScales()
    {
        final DoomPicture picture = compositionRef.getTexture();
        final int largest = picture.isEmpty() ? 1 :
            Math.max(1, Math.min(roomWidth / picture.getWidth(), roomHeight / picture.getHeight()));
        for ( int lines = 1; lines >= 0; lines-- ) {
            for ( int scale = largest; scale >= 1; scale-- ) {
                if ( choose(scale, scale, lines == 1, largest) ) {
                    return;
                }
            }
        }
        for ( int fraction = 2; fraction <= SMALLEST_FRACTION; fraction *= 2 ) {
            if ( choose(1, 1.0 / fraction, false, 1) ) {
                return;
            }
        }
        textureScale = 1;
        patchScale = 1.0 / SMALLEST_FRACTION;
        detailed = false;
        beside = true;
    }

    /**
    Takes the scales when the pictures fit with them, with the larger texture that the patches leave room for
    */
    private boolean choose(int scale, double ofPatches, boolean withLines, int largest)
    {
        boolean chosen = false;
        for ( int side = 1; side >= 0; side-- ) {
            int candidate = scale;
            if ( !fits(candidate, ofPatches, withLines, side == 1) ) {
                continue;
            }
            while ( candidate < largest && fits(candidate + 1, ofPatches, withLines, side == 1) ) {
                candidate++;
            }
            if ( !chosen || candidate > textureScale ) {
                textureScale = candidate;
                patchScale = ofPatches;
                detailed = withLines;
                beside = side == 1;
                chosen = true;
            }
        }
        return chosen;
    }

    private boolean fits(int scale, double ofPatches, boolean withLines, boolean atTheSide)
    {
        final int width = scale * compositionRef.getTexture().getWidth();
        final int height = scale * compositionRef.getTexture().getHeight() + DoomTextureLumpPainter.LINE_HEIGHT;
        final int gap = DoomTextureLumpPainter.GAP;
        final int freeWidth = atTheSide ? roomWidth - width - gap : roomWidth;
        final int freeHeight = atTheSide ? roomHeight : roomHeight - height - gap;
        return arrange(Math.max(1, freeWidth), ofPatches, withLines) && width <= roomWidth && height <= roomHeight &&
            rowsHeight <= freeHeight;
    }

    /**
    Puts the pictures of the patches in rows, from the upper left corner of the rows
    @return whether each patch is as narrow as the rows
    */
    private boolean arrange(int width, double scale, boolean withLines)
    {
        final int linesHeight = (withLines ? 2 : 1) * TILE_LINE_HEIGHT;
        boolean narrow = true;
        int x = 0;
        int y = 0;
        int rowHeight = 0;
        tiles.clear();
        rowsWidth = 0;
        for ( int p = 0; p < compositionRef.getPatchCount(); p++ ) {
            final DoomPicture picture = compositionRef.getPatchPicture(p);
            final int pictureWidth = (int)Math.ceil(scale * picture.getWidth());
            final int pictureHeight = (int)Math.ceil(scale * picture.getHeight());
            final int tileWidth =
                Math.max(pictureWidth, (int)Math.ceil(withLines ? lineWidths[p] : numberWidths[p]));
            if ( x > 0 && x + tileWidth > width ) {
                x = 0;
                y += rowHeight + TILE_GAP;
                rowHeight = 0;
            }
            narrow = narrow && tileWidth <= width;
            tiles.add(new int[] { x, y + linesHeight, x + pictureWidth, y + linesHeight + pictureHeight });
            rowsWidth = Math.max(rowsWidth, x + tileWidth);
            rowHeight = Math.max(rowHeight, linesHeight + pictureHeight);
            x += tileWidth + TILE_GAP;
        }
        rowsHeight = y + rowHeight;
        return narrow;
    }

    /** @return the width of the column of the labels, with the lines of any patch */
    public int getColumnWidth()
    {
        return columnWidth;
    }

    public int getTextureScale()
    {
        return textureScale;
    }

    /** @return the factor of the patches taken apart, below 1 when they are reduced */
    public double getPatchScale()
    {
        return patchScale;
    }

    /** @return whether the lines of each patch tell its name and its place, or only its number */
    public boolean isDetailed()
    {
        return detailed;
    }

    public int[] getTextureRectangle()
    {
        return texture.clone();
    }

    /** @return the picture of a patch taken apart */
    public int[] getPatchRectangle(int patch)
    {
        return tiles.get(patch).clone();
    }

    /** @return the patch inside the texture, cut to it, or null when it is out of it */
    public int[] getPatchFrame(int patch)
    {
        final DoomPicture picture = compositionRef.getPatchPicture(patch);
        final int x = compositionRef.getPlacement(patch).getOriginX();
        final int y = compositionRef.getPlacement(patch).getOriginY();
        final int left = Math.max(0, x);
        final int top = Math.max(0, y);
        final int right = Math.min(compositionRef.getTexture().getWidth(), x + picture.getWidth());
        final int bottom = Math.min(compositionRef.getTexture().getHeight(), y + picture.getHeight());
        if ( right <= left || bottom <= top ) {
            return null;
        }
        return new int[] { texture[0] + textureScale * left, texture[1] + textureScale * top,
            texture[0] + textureScale * right, texture[1] + textureScale * bottom };
    }
}
