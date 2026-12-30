import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomMapVertexPick`.

A vertex of the 3D model of a map of the Doom engine that the user picked in a view of the map (DoomMapVertexPicker): its
kind, its index among the vertices of the map (-1 when only the model has it) and where it is.
*/
export class DoomMapVertexPick {
    /** A vertex of the VERTEXES lump of the map */
    public static readonly MAP_VERTEX = 0;
    /** A corner of the polygon of a leaf of the BSP */
    public static readonly BSP_VERTEX = 1;
    /** An end of a piece of a texture with holes */
    public static readonly TEXTURE_VERTEX = 2;

    private readonly kind: number;
    private readonly vertex: number;
    private readonly position: Vector3Dd;

    public constructor(inKind: number, inVertex: number, inPosition: Vector3Dd) {
        this.kind = inKind;
        this.vertex = inVertex;
        this.position = inPosition;
    }

    public getKind(): number {
        return this.kind;
    }

    public getVertex(): number {
        return this.vertex;
    }

    public getPosition(): Vector3Dd {
        return this.position;
    }

    /**
    What to tell the user about a vertex that the map has not; empty for a vertex of the map
    */
    public getNote(): string {
        if (this.kind === DoomMapVertexPick.BSP_VERTEX) {
            return "BSP only, not in vertices[]";
        }
        if (this.kind === DoomMapVertexPick.TEXTURE_VERTEX) {
            return "Texture only, not in vertices[]";
        }
        return "";
    }
}
