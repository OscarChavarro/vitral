#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomBspTreePainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeLayout.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomBspTreePainter::NODE_FONT_SIZE = 13.0;
const double DoomBspTreePainter::LEAF_FONT_SIZE = 10.0;
const double DoomBspTreePainter::SELECTION_WIDTH = 4.0;
const ColorRgb DoomBspTreePainter::ARC_COLOR(0.55, 0.57, 0.6);
const ColorRgb DoomBspTreePainter::FRAME_COLOR(0.25, 0.27, 0.3);
const ColorRgb DoomBspTreePainter::TEXT_COLOR(0.0, 0.0, 0.0);

void DoomBspTreePainter::paintTree(Gizmo2DDrawList *out, const DoomBspTreeLayout &layout,
                                   const ColorRgb *const *selections, long selectionCount,
                                   const ColorRgb *const *leafSelections, long leafSelectionCount, double centerX,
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
            out->addOverlayLine(x0, y0, x1, y1, ARC_COLOR, 1.0);
        }
    }
    for (box = 0; box < layout.getNumberOfBoxes(); box++)
    {
        if (layout.isLeaf(box))
        {
            paintBox(out, layout, box, selectionOf(layout, box, leafSelections, leafSelectionCount), view);
        }
        else
        {
            paintBox(out, layout, box, selectionOf(layout, box, selections, selectionCount), view);
        }
    }
}

void DoomBspTreePainter::toDrawing(double pixelX, double pixelY, double centerX, double centerY, double scale,
                                   double viewWidth, double viewHeight, double *outPoint)
{
    outPoint[0] = centerX + (pixelX - viewWidth / 2.0) / scale;
    outPoint[1] = centerY + (pixelY - viewHeight / 2.0) / scale;
}

const ColorRgb *DoomBspTreePainter::selectionOf(const DoomBspTreeLayout &layout, long box,
                                                const ColorRgb *const *selections, long selectionCount)
{
    if (selections == NULL || layout.getElement(box) >= selectionCount)
    {
        return NULL;
    }
    return selections[layout.getElement(box)];
}

void DoomBspTreePainter::paintBox(Gizmo2DDrawList *out, const DoomBspTreeLayout &layout, long box,
                                  const ColorRgb *selection, const View &view)
{
    const double width = layout.getWidth(box) * view.scale;
    const double height = layout.getHeight(box) * view.scale;
    const double left = view.x(layout.getX(box)) - width / 2.0;
    const double top = view.y(layout.getY(box)) - height / 2.0;
    double border = SELECTION_WIDTH;
    const ColorRgb *frame = selection;

    if (selection == NULL)
    {
        border = 1.0;
        frame = &FRAME_COLOR;
    }
    if (!view.sees(left - border, top - border, left + width + border, top + height + border))
    {
        return;
    }
    out->addOverlayRectangle(left - border, top - border, width + 2.0 * border, height + 2.0 * border, *frame);
    out->addOverlayRectangle(left, top, width, height, layout.getColor(box));
    double fontSize = NODE_FONT_SIZE;
    long child = layout.getElement(box);
    if (layout.isLeaf(box))
    {
        fontSize = LEAF_FONT_SIZE;
        child = layout.getElement(box) | DoomBspNode::LEAF_FLAG;
    }
    const int size = (int)Math::round(fontSize * view.scale);
    if (size >= MINIMUM_FONT_SIZE)
    {
        out->addOverlayLabel(left + width / 2.0, top + height / 2.0, DoomBspNodePainter::getChildName(child),
                             TEXT_COLOR, size, Gizmo2DDrawList::Alignment::CENTER);
    }
}
