package vsdk.toolkit.render.doom;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachPair;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;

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
*/
public class DoomSectorReachPairPainter
{
    private static final ColorRgb WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static final ColorRgb RED = new ColorRgb(1.0, 0.45, 0.40);
    private static final ColorRgb GREEN = new ColorRgb(0.55, 1.0, 0.55);
    private static final ColorRgb GRAY = new ColorRgb(0.75, 0.75, 0.75);

    private DoomSectorReachPairPainter()
    {
    }

    /// BORROW: `outRef`: valid during the call.
    public static void paintHud(Gizmo2DDrawList outRef, DoomSectorReachPair pair)
    {
        final ArrayList<String> rows = getHudRows(pair);
        final ColorRgb bitColor = !pair.isCovered() ? GRAY : (pair.isRejected() ? RED : GREEN);
        for ( int i = 0; i < rows.size(); i++ ) {
            outRef.addOverlayLabel(DoomBspLeafPainter.HUD_MARGIN,
                DoomBspLeafPainter.HUD_TOP + (i + 1) * DoomBspLeafPainter.HUD_ROW_HEIGHT, rows.get(i),
                i == 0 ? WHITE : bitColor, DoomBspLeafPainter.HUD_FONT_SIZE, Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }

    /**
    The rows of the HUD: the two sectors and what the bit of the pair says
    */
    public static ArrayList<String> getHudRows(DoomSectorReachPair pair)
    {
        final ArrayList<String> rows = new ArrayList<String>();
        rows.add("Reject: sector " + pair.getFrom() + " to sector " + pair.getTo());
        if ( !pair.isCovered() ) {
            rows.add("no bit: the lump is shorter than the sectors need");
        }
        else if ( pair.isRejected() ) {
            rows.add("bit 1: rejected, the sight is not checked");
        }
        else {
            rows.add("bit 0: the sight is checked");
        }
        return rows;
    }
}
