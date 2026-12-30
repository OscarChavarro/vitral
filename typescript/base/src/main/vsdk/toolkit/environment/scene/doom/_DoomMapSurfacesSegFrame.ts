import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { DoomSurface } from "./DoomSurface.js";

/**
The C++ nested class `DoomMapSurfaces::SegFrame`.

The geometry of a seg along which its parts are made
*/
export class _DoomMapSurfacesSegFrame {
    private readonly start: Vector2Dd;
    private readonly end: Vector2Dd;
    private readonly firstColumn: number;
    private readonly length: number;
    private readonly lightLevel: number;
    private readonly scrolling: boolean;

    public constructor(
        inStart: Vector2Dd,
        inEnd: Vector2Dd,
        inFirstColumn: number,
        inLightLevel: number,
        inScrolling: boolean,
    ) {
        this.start = inStart;
        this.end = inEnd;
        this.firstColumn = inFirstColumn;
        this.length = Math.sqrt(
            (inEnd.x() - inStart.x()) * (inEnd.x() - inStart.x()) +
                (inEnd.y() - inStart.y()) * (inEnd.y() - inStart.y()),
        );
        this.lightLevel = inLightLevel;
        this.scrolling = inScrolling;
    }

    public getFirstColumn(): number {
        return this.firstColumn;
    }

    public getLength(): number {
        return this.length;
    }

    public getLightLevel(): number {
        return this.lightLevel;
    }

    /**
    The wall between the columns of the texture from and to, the heights bottom and top, and the row of the
    texture at the height 0 (its middle: the row at the height z is middle - z)
    */
    public quad(
        image: string,
        from: number,
        to: number,
        bottom: number,
        top: number,
        middle: number,
        sidePart: number,
    ): DoomSurface {
        const a = this.length > 0.0 ? (from - this.firstColumn) / this.length : 0.0;
        const b = this.length > 0.0 ? (to - this.firstColumn) / this.length : 0.0;
        const p = new Vector2Dd(
            this.start.x() + a * (this.end.x() - this.start.x()),
            this.start.y() + a * (this.end.y() - this.start.y()),
        );
        const q = new Vector2Dd(
            this.start.x() + b * (this.end.x() - this.start.x()),
            this.start.y() + b * (this.end.y() - this.start.y()),
        );
        const vertices = new ArrayList<Vector3Dd>();
        vertices.add(new Vector3Dd(p.x(), p.y(), bottom));
        vertices.add(new Vector3Dd(q.x(), q.y(), bottom));
        vertices.add(new Vector3Dd(q.x(), q.y(), top));
        vertices.add(new Vector3Dd(p.x(), p.y(), top));
        const texels = new ArrayList<Vector2Dd>();
        texels.add(new Vector2Dd(from, middle - bottom));
        texels.add(new Vector2Dd(to, middle - bottom));
        texels.add(new Vector2Dd(to, middle - top));
        texels.add(new Vector2Dd(from, middle - top));
        return new DoomSurface(DoomSurface.WALL, image, this.lightLevel, vertices, texels, this.scrolling, sidePart);
    }
}
