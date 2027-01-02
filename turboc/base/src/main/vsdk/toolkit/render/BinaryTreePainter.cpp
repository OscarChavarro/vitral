#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/BinaryTreePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double BinaryTreePainter::NODE_FONT_SIZE = 13.0;
const double BinaryTreePainter::LEAF_FONT_SIZE = 10.0;
const double BinaryTreePainter::SELECTION_WIDTH = 4.0;
const ColorRgb BinaryTreePainter::ARC_COLOR(0.55, 0.57, 0.6);
const ColorRgb BinaryTreePainter::FRAME_COLOR(0.25, 0.27, 0.3);
const ColorRgb BinaryTreePainter::TEXT_COLOR(0.0, 0.0, 0.0);

void BinaryTreePainter::paintTree(Gizmo2DDrawList *outRef, const BinaryTreeLayout &layout,
                                  const ColorRgb *const *selectionsRef, long selectionCount,
                                  const ColorRgb *const *leafSelectionsRef, long leafSelectionCount, double centerX,
                                  double centerY, double scale, double viewWidth, double viewHeight)
{
    long box;
    const View view(centerX, centerY, scale, viewWidth, viewHeight);

    for (box = 1; box < layout.getNumberOfBoxes(); box++)
    {
        const long parent = layout.getParent(box);
        const double x0 = view.x(layout.getX(parent));
        const double y0 = view.y(layout.getY(parent) + layout.getHeight(parent) / 2.0);
        const double x1 = view.x(layout.getX(box));
        const double y1 = view.y(layout.getY(box) - layout.getHeight(box) / 2.0);
        if (view.sees(Math::min(x0, x1), Math::min(y0, y1), Math::max(x0, x1), Math::max(y0, y1)))
        {
            outRef->addOverlayLine(x0, y0, x1, y1, ARC_COLOR, 1.0);
        }
    }
    for (box = 0; box < layout.getNumberOfBoxes(); box++)
    {
        if (layout.isLeaf(box))
        {
            paintBox(outRef, layout, box, selectionOf(layout, box, leafSelectionsRef, leafSelectionCount), view);
        }
        else
        {
            paintBox(outRef, layout, box, selectionOf(layout, box, selectionsRef, selectionCount), view);
        }
    }
}

void BinaryTreePainter::toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale,
                                  double viewWidth, double viewHeight, double *outPointRef)
{
    outPointRef[0] = centerX + (pixelX - viewWidth / 2.0) / scale;
    outPointRef[1] = centerY + (pixelY - viewHeight / 2.0) / scale;
}

const ColorRgb *BinaryTreePainter::selectionOf(const BinaryTreeLayout &layout, long box,
                                               const ColorRgb *const *selectionsRef, long selectionCount)
{
    if (selectionsRef == NULL || layout.getElement(box) >= selectionCount)
    {
        return NULL;
    }
    return selectionsRef[layout.getElement(box)];
}

void BinaryTreePainter::paintBox(Gizmo2DDrawList *outRef, const BinaryTreeLayout &layout, long box,
                                 const ColorRgb *selectionRef, const View &view)
{
    const double width = layout.getWidth(box) * view.getScale();
    const double height = layout.getHeight(box) * view.getScale();
    const double left = view.x(layout.getX(box)) - width / 2.0;
    const double top = view.y(layout.getY(box)) - height / 2.0;
    double border = SELECTION_WIDTH;
    /// BORROW: parameter `selectionRef`, `FRAME_COLOR`; valid in this function; never deleted here.
    const ColorRgb *frameRef = selectionRef;

    if (selectionRef == NULL)
    {
        border = 1.0;
        frameRef = &FRAME_COLOR;
    }
    if (!view.sees(left - border, top - border, left + width + border, top + height + border))
    {
        return;
    }
    outRef->addOverlayRectangle(left - border, top - border, width + 2.0 * border, height + 2.0 * border, *frameRef);
    outRef->addOverlayRectangle(left, top, width, height, layout.getColor(box));
    double fontSize = NODE_FONT_SIZE;
    if (layout.isLeaf(box))
    {
        fontSize = LEAF_FONT_SIZE;
    }
    const int size = (int)Math::round(fontSize * view.getScale());
    if (size >= MINIMUM_FONT_SIZE)
    {
        String text;
        if (layout.isLeaf(box))
        {
            text = "s";
        }
        text += String::valueOf(layout.getElement(box));
        outRef->addOverlayLabel(left + width / 2.0, top + height / 2.0, text, TEXT_COLOR, size,
                                Gizmo2DDrawList::Alignment::CENTER);
    }
}
