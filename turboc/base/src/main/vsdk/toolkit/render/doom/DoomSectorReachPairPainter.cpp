#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const ColorRgb DoomSectorReachPairPainter::WHITE(1.0, 1.0, 1.0);
const ColorRgb DoomSectorReachPairPainter::RED(1.0, 0.45, 0.40);
const ColorRgb DoomSectorReachPairPainter::GREEN(0.55, 1.0, 0.55);
const ColorRgb DoomSectorReachPairPainter::GRAY(0.75, 0.75, 0.75);

void DoomSectorReachPairPainter::paintHud(Gizmo2DDrawList *outRef, const DoomSectorReachPair &pair)
{
    const ArrayList<String> rows = getHudRows(pair);
    /// BORROW: `GRAY`, `GREEN`, `RED`; valid in this function; never deleted here.
    const ColorRgb *bitColorRef = &GREEN;
    long i;

    if (!pair.isCovered())
    {
        bitColorRef = &GRAY;
    }
    else if (pair.isRejected())
    {
        bitColorRef = &RED;
    }
    for (i = 0; i < rows.size(); i++)
    {
        /// BORROW: `bitColorRef`, `WHITE`; valid in this function; never deleted here.
        const ColorRgb *colorRef = bitColorRef;
        if (i == 0)
        {
            colorRef = &WHITE;
        }
        outRef->addOverlayLabel(DoomBspLeafPainter::HUD_MARGIN,
                             DoomBspLeafPainter::HUD_TOP + (i + 1) * DoomBspLeafPainter::HUD_ROW_HEIGHT, rows.get(i),
                             *colorRef, DoomBspLeafPainter::HUD_FONT_SIZE, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

ArrayList<String> DoomSectorReachPairPainter::getHudRows(const DoomSectorReachPair &pair)
{
    ArrayList<String> rows;
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String first("Reject: sector ");
    first += String::valueOf(pair.getFrom());
    first += " to sector ";
    first += String::valueOf(pair.getTo());
    rows.add(first);
    if (!pair.isCovered())
    {
        rows.add(String("no bit: the lump is shorter than the sectors need"));
    }
    else if (pair.isRejected())
    {
        rows.add(String("bit 1: rejected, the sight is not checked"));
    }
    else
    {
        rows.add(String("bit 0: the sight is checked"));
    }
    return rows;
}
