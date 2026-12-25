#ifndef __DOOM_REACH_PAIR_PAINTER__
#define __DOOM_REACH_PAIR_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class DoomSectorReachPair;
class Gizmo2DDrawList;

/**
Writes a cell of the REJECT matrix of a map of the Doom engine
(DoomSectorReachPair) in the upper left corner of the view, under the name of
the map, where the table of a leaf goes (DoomBspLeafPainter): the two sectors
(`Reject: sector 12 to sector 30`) in white and what the bit of the pair says,
in red when the reach is rejected (`bit 1: rejected, the sight is not
checked`), in green when the engine checks the line of sight (`bit 0: the
sight is checked`) and in gray when the lump has no bit for the pair. The
sight line between both sectors and their numbers go in the scene, as a line
of the map (`DoomMapLinePainter`).

C++ port of Java's `vsdk.toolkit.render.doom.DoomSectorReachPairPainter`.
*/
class DoomSectorReachPairPainter
{
  private:
    static const ColorRgb WHITE;
    static const ColorRgb RED;
    static const ColorRgb GREEN;
    static const ColorRgb GRAY;

    // No instances
    DoomSectorReachPairPainter();

  public:
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paintHud(Gizmo2DDrawList *outRef, const DoomSectorReachPair &pair);

    /**
    The rows of the HUD: the two sectors and what the bit of the pair says
    */
    static ArrayList<String> getHudRows(const DoomSectorReachPair &pair);
};

#endif
