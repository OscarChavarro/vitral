import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.
Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image. Those of a scrolling surface move: at each tic the
image is one column further, so that it goes to the left.
*/
export class DoomSurface {
    public static readonly FLOOR = 0;
    public static readonly CEILING = 1;
    public static readonly WALL = 2;
    public static readonly NO_SIDE_PART = -1;

    private readonly kind: number;
    private readonly image: string;
    private readonly lightLevel: number;
    private readonly vertices: ArrayList<Vector3Dd>;
    private readonly texels: ArrayList<Vector2Dd>;
    private readonly scrolling: boolean;
    private readonly sidePart: number;

    /**
    vertices and texels have the same size
    */
    public constructor(
        inKind: number = DoomSurface.FLOOR,
        inImage = "",
        inLightLevel = 0,
        inVertices: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>(),
        inTexels: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>(),
        inScrolling = false,
        inSidePart: number = DoomSurface.NO_SIDE_PART,
    ) {
        this.kind = inKind;
        this.image = inImage;
        this.lightLevel = inLightLevel;
        this.vertices = new ArrayList<Vector3Dd>(inVertices);
        this.texels = new ArrayList<Vector2Dd>(inTexels);
        this.scrolling = inScrolling;
        this.sidePart = inSidePart;
    }

    public getKind(): number {
        return this.kind;
    }

    /**
    Whether its image is a flat (floors and ceilings) or a wall texture
    */
    public isFlat(): boolean {
        return this.kind !== DoomSurface.WALL;
    }

    public getImage(): string {
        return this.image;
    }

    public getLightLevel(): number {
        return this.lightLevel;
    }

    public getVertices(): ArrayList<Vector3Dd> {
        return this.vertices;
    }

    public getTexels(): ArrayList<Vector2Dd> {
        return this.texels;
    }

    public isScrolling(): boolean {
        return this.scrolling;
    }

    /**
    The part of its side that a wall is (DoomMapDynamicState.UPPER, MIDDLE or LOWER), or NO_SIDE_PART
    */
    public getSidePart(): number {
        return this.sidePart;
    }
}
