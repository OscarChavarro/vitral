#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomSectorReachRejectionTablePainter::GRID_SIZE = 6.0;
const double DoomSectorReachRejectionTablePainter::SELECTION_WIDTH = 3.0;
const double DoomSectorReachRejectionTablePainter::SELECTION_SIZE = 10.0;
const double DoomSectorReachRejectionTablePainter::LABEL_GAP = 4.0;
const ColorRgb DoomSectorReachRejectionTablePainter::REJECTED_COLOR(0.78, 0.22, 0.20);
const ColorRgb DoomSectorReachRejectionTablePainter::CHECKED_COLOR(0.82, 0.92, 0.80);
const ColorRgb DoomSectorReachRejectionTablePainter::DIAGONAL_COLOR(0.45, 0.47, 0.50);
const ColorRgb DoomSectorReachRejectionTablePainter::MISSING_COLOR(0.88, 0.88, 0.88);
const ColorRgb DoomSectorReachRejectionTablePainter::GRID_COLOR(1.0, 1.0, 1.0);
const ColorRgb DoomSectorReachRejectionTablePainter::FRAME_COLOR(0.25, 0.27, 0.30);
const ColorRgb DoomSectorReachRejectionTablePainter::TEXT_COLOR(0.34, 0.38, 0.42);
const ColorRgb DoomSectorReachRejectionTablePainter::SELECTED_TEXT_COLOR(0.80, 0.40, 0.0);
const ColorRgb DoomSectorReachRejectionTablePainter::YELLOW(1.0, 1.0, 0.0);
const ColorRgb DoomSectorReachRejectionTablePainter::BLACK(0.0, 0.0, 0.0);
const long DoomSectorReachRejectionTablePainter::STEPS[STEP_COUNT] = { 1, 2, 5 };

// C++ port note: Java's Integer.MAX_VALUE, the largest int of 32 bits, as a long
static const long LARGEST_STEP = 0x7FFFFFFFL;

void DoomSectorReachRejectionTablePainter::paintTable(Gizmo2DDrawList *outRef, const DoomSectorReachRejectionTable &table,
                                                      long selectedFrom, long selectedTo, double centerX,
                                                      double centerY, double scale, int viewWidth, int viewHeight)
{
    const long count = table.getSectorCount();
    long row;
    long column;

    if (count <= 0)
    {
        return;
    }
    const double left = toView(0.0, centerX, scale, viewWidth);
    const double top = toView(0.0, centerY, scale, viewHeight);
    const long firstColumn = Math::max(0L, (long)Math::floor(-left / scale));
    const long lastColumn = Math::min(count - 1, (long)Math::floor((viewWidth - left) / scale));
    const long firstRow = Math::max(0L, (long)Math::floor(-top / scale));
    const long lastRow = Math::min(count - 1, (long)Math::floor((viewHeight - top) / scale));
    const double side = count * scale;

    outRef->addOverlayRectangle(left - 1.0, top - 1.0, side + 2.0, side + 2.0, FRAME_COLOR);
    for (row = firstRow; row <= lastRow; row++)
    {
        long start = firstColumn;
        while (start <= lastColumn)
        {
            /// BORROW: `getCellColor`; valid in this function; never deleted here.
            const ColorRgb *colorRef = &getCellColor(table, row, start);
            long end = start + 1;
            while (end <= lastColumn && &getCellColor(table, row, end) == colorRef)
            {
                end++;
            }
            outRef->addOverlayRectangle(left + start * scale, top + row * scale, (end - start) * scale, scale, *colorRef);
            start = end;
        }
    }
    if (scale >= GRID_SIZE)
    {
        for (column = firstColumn + 1; column <= lastColumn; column++)
        {
            const double x = left + column * scale;
            outRef->addOverlayLine(x, top + firstRow * scale, x, top + (lastRow + 1) * scale, GRID_COLOR, 1.0);
        }
        for (row = firstRow + 1; row <= lastRow; row++)
        {
            const double y = top + row * scale;
            outRef->addOverlayLine(left + firstColumn * scale, y, left + (lastColumn + 1) * scale, y, GRID_COLOR, 1.0);
        }
    }
    paintIndexes(outRef, count, selectedFrom, selectedTo, left, top, scale, viewWidth, viewHeight);
    if (selectedFrom >= 0 && selectedTo >= 0 && selectedFrom < count && selectedTo < count)
    {
        const double size = Math::max(scale, SELECTION_SIZE);
        const double x = left + (selectedTo + 0.5) * scale - size / 2.0;
        const double y = top + (selectedFrom + 0.5) * scale - size / 2.0;
        paintFrame(outRef, x, y, size, BLACK, SELECTION_WIDTH + 2.0);
        paintFrame(outRef, x, y, size, YELLOW, SELECTION_WIDTH);
    }
}

const ColorRgb &DoomSectorReachRejectionTablePainter::getCellColor(const DoomSectorReachRejectionTable &table,
                                                                   long from, long to)
{
    if (from == to)
    {
        return DIAGONAL_COLOR;
    }
    if (!table.covers(from, to))
    {
        return MISSING_COLOR;
    }
    if (table.isRejected(from, to))
    {
        return REJECTED_COLOR;
    }
    return CHECKED_COLOR;
}

long DoomSectorReachRejectionTablePainter::pickCell(const DoomSectorReachRejectionTable &table, double x, double y)
{
    const long count = table.getSectorCount();

    if (x < 0.0 || y < 0.0 || x >= count || y >= count)
    {
        return NO_CELL;
    }
    const long to = (long)Math::floor(x);
    const long from = (long)Math::floor(y);
    if (from == to)
    {
        return NO_CELL;
    }
    return from * count + to;
}

void DoomSectorReachRejectionTablePainter::toDrawing(double pixelX, double pixelY, double centerX, double centerY,
                                                     double scale, int viewWidth, int viewHeight, double *outPointRef)
{
    outPointRef[0] = centerX + (pixelX - viewWidth / 2.0) / scale;
    outPointRef[1] = centerY + (pixelY - viewHeight / 2.0) / scale;
}

long DoomSectorReachRejectionTablePainter::getIndexStep(double scale, double room)
{
    long power = 1;
    long i;

    while (power < LARGEST_STEP / 10)
    {
        for (i = 0; i < STEP_COUNT; i++)
        {
            if (STEPS[i] * power * scale >= room)
            {
                return STEPS[i] * power;
            }
        }
        power *= 10;
    }
    return power;
}

void DoomSectorReachRejectionTablePainter::paintIndexes(Gizmo2DDrawList *outRef, long count, long selectedFrom,
                                                        long selectedTo, double left, double top, double scale,
                                                        int viewWidth, int viewHeight)
{
    const long digits = String::valueOf(count - 1).length();
    const double textWidth = 0.62 * FONT_SIZE * digits;
    const long rowStep = getIndexStep(scale, 1.4 * FONT_SIZE);
    const long columnStep = getIndexStep(scale, textWidth + 2.0 * LABEL_GAP);
    const double rowX = left - LABEL_GAP - textWidth / 2.0;
    const double columnY = top - LABEL_GAP - FONT_SIZE / 2.0;
    long row;
    long column;

    for (row = 0; row < count; row += rowStep)
    {
        if (row != selectedFrom)
        {
            paintIndex(outRef, row, rowX, top + (row + 0.5) * scale, TEXT_COLOR, viewWidth, viewHeight);
        }
    }
    for (column = 0; column < count; column += columnStep)
    {
        if (column != selectedTo)
        {
            paintIndex(outRef, column, left + (column + 0.5) * scale, columnY, TEXT_COLOR, viewWidth, viewHeight);
        }
    }
    if (selectedFrom >= 0 && selectedFrom < count)
    {
        paintIndex(outRef, selectedFrom, rowX, top + (selectedFrom + 0.5) * scale, SELECTED_TEXT_COLOR, viewWidth,
                   viewHeight);
    }
    if (selectedTo >= 0 && selectedTo < count)
    {
        paintIndex(outRef, selectedTo, left + (selectedTo + 0.5) * scale, columnY, SELECTED_TEXT_COLOR, viewWidth,
                   viewHeight);
    }
}

void DoomSectorReachRejectionTablePainter::paintIndex(Gizmo2DDrawList *outRef, long index, double x, double y,
                                                      const ColorRgb &color, int viewWidth, int viewHeight)
{
    if (x < -FONT_SIZE * 4 || y < -FONT_SIZE || x > viewWidth + FONT_SIZE * 4 || y > viewHeight + FONT_SIZE)
    {
        return;
    }
    outRef->addOverlayLabel(x, y, String::valueOf(index), color, FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}

void DoomSectorReachRejectionTablePainter::paintFrame(Gizmo2DDrawList *outRef, double x, double y, double size,
                                                      const ColorRgb &color, double width)
{
    outRef->addOverlayLine(x, y, x + size, y, color, width);
    outRef->addOverlayLine(x + size, y, x + size, y + size, color, width);
    outRef->addOverlayLine(x + size, y + size, x, y + size, color, width);
    outRef->addOverlayLine(x, y + size, x, y, color, width);
}

double DoomSectorReachRejectionTablePainter::toView(double drawing, double center, double scale, int viewSize)
{
    return (drawing - center) * scale + viewSize / 2.0;
}
