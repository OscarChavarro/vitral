import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomMapLinePick`.

A horizontal line of the 3D model of a map of the Doom engine that the user picked in a view of the map
(DoomMapLinePicker): its kind, its index among the lines of the map (-1 when only the model has it), the side of the line
where the pointer is and its point that is the nearest to the pointer.
*/
export class DoomMapLinePick {
    /** A line of the LINEDEFS lump of the map */
    public static readonly MAP_LINE = 0;
    /** An edge of the polygon of a leaf of the BSP */
    public static readonly BSP_EDGE = 1;
    /** An edge between the triangles that such a polygon is drawn with */
    public static readonly TRIANGULATION_EDGE = 2;

    private readonly kind: number;
    private readonly line: number;
    private readonly side: number;
    private readonly position: Vector3Dd;

    public constructor(inKind: number, inLine: number, inSide: number, inPosition: Vector3Dd) {
        this.kind = inKind;
        this.line = inLine;
        this.side = inSide;
        this.position = inPosition;
    }

    public getKind(): number {
        return this.kind;
    }

    public getLine(): number {
        return this.line;
    }

    /**
    The front side (0), at the right of the line, or the back side (1), at its left; -1 for a line that the map has not
    */
    public getSide(): number {
        return this.side;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    /**
    What to tell the user about a line that the map has not; empty for a line of the map
    @param array the name of the array of the map that has not the line, such as "lineDefs"
    */
    public getNote(array: string): string {
        if (this.kind === DoomMapLinePick.BSP_EDGE) {
            return "BSP only, not in " + array + "[]";
        }
        if (this.kind === DoomMapLinePick.TRIANGULATION_EDGE) {
            return "Triangulation only, not in " + array + "[]";
        }
        return "";
    }
}
