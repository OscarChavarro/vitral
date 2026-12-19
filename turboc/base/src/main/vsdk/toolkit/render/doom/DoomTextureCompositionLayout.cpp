#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

DoomTextureCompositionLayout::DoomTextureCompositionLayout(const DoomTextureComposition& inComposition,
                                                           int viewportWidth, int viewportHeight,
                                                           const InputGizmo2DPainter::TextMeasurer* measurer)
    : composition(&inComposition), columnWidth(0), lineWidths(), numberWidths(), roomWidth(1), roomHeight(1),
      tiles(), textureScale(1), patchScale(1.0), detailed(FALSE), beside(TRUE), rowsWidth(0), rowsHeight(0)
{
    const long margin = DoomTextureLumpPainter::MARGIN;
    const long gap = DoomTextureLumpPainter::GAP;
    const long count = composition->getPatchCount();
    double widest = widestOf(DoomTextureCompositionPainter::getLabels(*composition),
        DoomTextureLumpPainter::FONT_SIZE, measurer);
    long p;
    long i;

    for ( p = 0; p < count; p++ ) {
        // The lines of the selected patch are in the column: it does not change of width with the selection
        widest = Math::max(widest, widestOf(DoomTextureCompositionPainter::getPatchLabels(*composition, p),
            DoomTextureLumpPainter::FONT_SIZE, measurer));
        lineWidths.add(widestOf(DoomTextureCompositionPainter::getTileLabels(*composition, p, TRUE),
            TILE_FONT_SIZE, measurer));
        numberWidths.add(widestOf(DoomTextureCompositionPainter::getTileLabels(*composition, p, FALSE),
            TILE_FONT_SIZE, measurer));
    }
    columnWidth = (long)Math::ceil(widest);
    roomWidth = Math::max(1L, viewportWidth - 2 * margin - columnWidth - gap);
    roomHeight = Math::max(1L, viewportHeight - 2 * margin);
    chooseScales();

    fits(textureScale, patchScale, detailed, beside);
    const long textureWidth = textureScale * composition->getTexture().getWidth();
    const long textureHeight = textureScale * composition->getTexture().getHeight();
    const long textureBlock = textureHeight + DoomTextureLumpPainter::LINE_HEIGHT;
    const long totalWidth = beside ? textureWidth + gap + rowsWidth : Math::max(textureWidth, rowsWidth);
    const long totalHeight = beside ? Math::max(textureBlock, rowsHeight) : textureBlock + gap + rowsHeight;
    const long left = margin + Math::max(0L, roomWidth - totalWidth) / 2;
    const long top = margin + Math::max(0L, roomHeight - totalHeight) / 2;
    const long textureLeft = beside ? left : left + (totalWidth - textureWidth) / 2;
    const long textureTop = beside ? top + (totalHeight - textureBlock) / 2 : top;
    texture[0] = textureLeft;
    texture[1] = textureTop;
    texture[2] = textureLeft + textureWidth;
    texture[3] = textureTop + textureHeight;
    const long rowsLeft = beside ? left + textureWidth + gap : left + (totalWidth - rowsWidth) / 2;
    const long rowsTop = beside ? top + (totalHeight - rowsHeight) / 2 : top + textureBlock + gap;
    for ( i = 0; i < 4 * count; i++ ) {
        tiles.set(i, tiles.get(i) + (i % 2 == 0 ? rowsLeft : rowsTop));
    }
}

double DoomTextureCompositionLayout::widestOf(const ArrayList<String>& labels, int fontSize,
                                              const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        width = Math::max(width, (double)measurer->getTextWidth(labels.get(i), fontSize));
    }
    return width;
}

void DoomTextureCompositionLayout::chooseScales()
{
    const DoomPicture& picture = composition->getTexture();
    long largest = 1;
    long scale;
    int lines;
    int fraction;

    if ( !picture.isEmpty() ) {
        largest = Math::max(1L, Math::min(roomWidth / picture.getWidth(), roomHeight / picture.getHeight()));
    }
    for ( lines = 1; lines >= 0; lines-- ) {
        for ( scale = largest; scale >= 1; scale-- ) {
            if ( choose(scale, (double)scale, lines == 1, largest) ) {
                return;
            }
        }
    }
    for ( fraction = 2; fraction <= SMALLEST_FRACTION; fraction *= 2 ) {
        if ( choose(1, 1.0 / fraction, FALSE, 1) ) {
            return;
        }
    }
    textureScale = 1;
    patchScale = 1.0 / SMALLEST_FRACTION;
    detailed = FALSE;
    beside = TRUE;
}

BOOLEAN DoomTextureCompositionLayout::choose(long scale, double ofPatches, BOOLEAN withLines, long largest)
{
    BOOLEAN chosen = FALSE;
    int side;

    for ( side = 1; side >= 0; side-- ) {
        long candidate = scale;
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
            chosen = TRUE;
        }
    }
    return chosen;
}

BOOLEAN DoomTextureCompositionLayout::fits(long scale, double ofPatches, BOOLEAN withLines, BOOLEAN atTheSide)
{
    const long width = scale * composition->getTexture().getWidth();
    const long height = scale * composition->getTexture().getHeight() + DoomTextureLumpPainter::LINE_HEIGHT;
    const long gap = DoomTextureLumpPainter::GAP;
    const long freeWidth = atTheSide ? roomWidth - width - gap : roomWidth;
    const long freeHeight = atTheSide ? roomHeight : roomHeight - height - gap;

    return arrange(Math::max(1L, freeWidth), ofPatches, withLines) && width <= roomWidth &&
        height <= roomHeight && rowsHeight <= freeHeight;
}

BOOLEAN DoomTextureCompositionLayout::arrange(long width, double scale, BOOLEAN withLines)
{
    const long linesHeight = (withLines ? 2 : 1) * TILE_LINE_HEIGHT;
    BOOLEAN narrow = TRUE;
    long x = 0;
    long y = 0;
    long rowHeight = 0;
    long p;

    tiles.clear();
    rowsWidth = 0;
    for ( p = 0; p < composition->getPatchCount(); p++ ) {
        const DoomPicture& picture = composition->getPatchPicture(p);
        const long pictureWidth = (long)Math::ceil(scale * picture.getWidth());
        const long pictureHeight = (long)Math::ceil(scale * picture.getHeight());
        const double linesWidth = withLines ? lineWidths.get(p) : numberWidths.get(p);
        const long tileWidth = Math::max(pictureWidth, (long)Math::ceil(linesWidth));
        if ( x > 0 && x + tileWidth > width ) {
            x = 0;
            y += rowHeight + TILE_GAP;
            rowHeight = 0;
        }
        narrow = narrow && tileWidth <= width;
        tiles.add(x);
        tiles.add(y + linesHeight);
        tiles.add(x + pictureWidth);
        tiles.add(y + linesHeight + pictureHeight);
        rowsWidth = Math::max(rowsWidth, x + tileWidth);
        rowHeight = Math::max(rowHeight, linesHeight + pictureHeight);
        x += tileWidth + TILE_GAP;
    }
    rowsHeight = y + rowHeight;
    return narrow;
}

void DoomTextureCompositionLayout::getTextureRectangle(long outRectangle[4]) const
{
    int i;

    for ( i = 0; i < 4; i++ ) {
        outRectangle[i] = texture[i];
    }
}

void DoomTextureCompositionLayout::getPatchRectangle(long patch, long outRectangle[4]) const
{
    int i;

    for ( i = 0; i < 4; i++ ) {
        outRectangle[i] = tiles.get(4 * patch + i);
    }
}

BOOLEAN DoomTextureCompositionLayout::getPatchFrame(long patch, long outRectangle[4]) const
{
    const DoomPicture& picture = composition->getPatchPicture(patch);
    const long x = composition->getPlacement(patch).getOriginX();
    const long y = composition->getPlacement(patch).getOriginY();
    const long left = Math::max(0L, x);
    const long top = Math::max(0L, y);
    const long right = Math::min(composition->getTexture().getWidth(), x + picture.getWidth());
    const long bottom = Math::min(composition->getTexture().getHeight(), y + picture.getHeight());

    if ( right <= left || bottom <= top ) {
        return FALSE;
    }
    outRectangle[0] = texture[0] + textureScale * left;
    outRectangle[1] = texture[1] + textureScale * top;
    outRectangle[2] = texture[0] + textureScale * right;
    outRectangle[3] = texture[1] + textureScale * bottom;
    return TRUE;
}
