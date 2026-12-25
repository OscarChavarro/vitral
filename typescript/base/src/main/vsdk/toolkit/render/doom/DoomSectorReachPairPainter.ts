import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { DoomSectorReachPair } from "../../environment/geometry/doom/DoomSectorReachPair.js";
import { Gizmo2DDrawList } from "../gizmo/Gizmo2DDrawList.js";
import { DoomBspLeafPainter } from "./DoomBspLeafPainter.js";

/**
Port of `vsdk.toolkit.render.doom.DoomSectorReachPairPainter`.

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
export class DoomSectorReachPairPainter {
    private static readonly WHITE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly RED = new ColorRgb(1.0, 0.45, 0.4);
    private static readonly GREEN = new ColorRgb(0.55, 1.0, 0.55);
    private static readonly GRAY = new ColorRgb(0.75, 0.75, 0.75);

    private constructor() {}

    /// BORROW: `outRef`: valid during the call
    public static paintHud(outRef: Gizmo2DDrawList, pair: DoomSectorReachPair): void {
        const self = DoomSectorReachPairPainter;
        const rows = self.getHudRows(pair);
        const bitColor = !pair.isCovered() ? self.GRAY : pair.isRejected() ? self.RED : self.GREEN;
        for (let i = 0; i < rows.size(); i++) {
            outRef.addOverlayLabel(
                DoomBspLeafPainter.HUD_MARGIN,
                DoomBspLeafPainter.HUD_TOP + (i + 1) * DoomBspLeafPainter.HUD_ROW_HEIGHT,
                rows.get(i),
                i === 0 ? self.WHITE : bitColor,
                DoomBspLeafPainter.HUD_FONT_SIZE,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }

    /**
    The rows of the HUD: the two sectors and what the bit of the pair says
    */
    public static getHudRows(pair: DoomSectorReachPair): ArrayList<string> {
        const rows = new ArrayList<string>();
        rows.add("Reject: sector " + String(pair.getFrom()) + " to sector " + String(pair.getTo()));
        if (!pair.isCovered()) {
            rows.add("no bit: the lump is shorter than the sectors need");
        } else if (pair.isRejected()) {
            rows.add("bit 1: rejected, the sight is not checked");
        } else {
            rows.add("bit 0: the sight is checked");
        }
        return rows;
    }
}
