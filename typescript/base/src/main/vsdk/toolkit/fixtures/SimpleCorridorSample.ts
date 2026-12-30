import { Math as JavaMath } from "../../../java/lang/Math.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import type { GizmoPrimitiveSink } from "../render/gizmo/GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.fixtures.SimpleCorridorSample`.

Geometry of a sample scene used by the examples: a cross of four corridors
(along +x, +y, -x and -y) around a square room centered at the origin, with
a floor at z = 0 and a ceiling at z = `getHeight()`, all of them made of
square tiles separated by `getInterSpace()`. The tiles face the inside of
the corridors (they are meant to be drawn with back face culling).

`paint` adds the tiles as opaque triangles, in groups of the same color:

- The floor (`FLOOR_COLOR`): the room, then the four corridors.
- The ceiling (`CEILING_COLOR`): the room, then the four corridors.
- The walls at the end of the corridors (`END_WALL_COLORS`, one per
  corridor).
- For each corridor, its two side walls (`SIDE_WALL_COLOR`).

The corridors are copies of the one along -x, turned 0, 90, 180 and 270
degrees around z; the ceiling is the floor turned 180 degrees around x and
raised to the height of the corridor.

The WebGL adapter (`WebGLSimpleCorridorSample`) only draws these triangles.
*/
export class SimpleCorridorSample {
    public static readonly FLOOR_COLOR = new ColorRgb(0.5, 0.5, 0.9);
    public static readonly CEILING_COLOR = new ColorRgb(0.0, 0.0, 1.0);
    public static readonly END_WALL_COLORS: readonly ColorRgb[] = [
        new ColorRgb(0.9, 0.5, 0.5),
        new ColorRgb(0.5, 0.9, 0.5),
        new ColorRgb(1.0, 0.0, 0.0),
        new ColorRgb(0.0, 1.0, 0.0),
    ];
    public static readonly SIDE_WALL_COLOR = new ColorRgb(0.9, 0.5, 0.8);
    /// Distance under the floor of the tiles of the room
    public static readonly ROOM_FLOOR_OFFSET = 0.005;
    /// Distance under the floor of the tiles of the corridors
    public static readonly CORRIDOR_FLOOR_OFFSET = 0.001;

    private readonly width: number;
    private readonly widthTiles: number;
    private readonly length: number;
    private readonly lengthTiles: number;
    private readonly height: number;
    private readonly heightTiles: number;
    private readonly interSpace: number;

    /**
    A corridor 6 wide (6 tiles), 20 long (20 tiles) and 4 high (4 tiles),
    with 0.05 between tiles.
    */
    public constructor() {
        this.width = 6;
        this.widthTiles = 6;
        this.length = 20;
        this.lengthTiles = 20;
        this.height = 4;
        this.heightTiles = 4;
        this.interSpace = 0.05;
    }

    public getWidth(): number {
        return this.width;
    }

    public getWidthTiles(): number {
        return this.widthTiles;
    }

    public getLength(): number {
        return this.length;
    }

    public getLengthTiles(): number {
        return this.lengthTiles;
    }

    public getHeight(): number {
        return this.height;
    }

    public getHeightTiles(): number {
        return this.heightTiles;
    }

    public getInterSpace(): number {
        return this.interSpace;
    }

    /**
    Adds the tiles, as triangles, in the order of the class description.
    @param outRef sink receiving the triangles
    */
    /// BORROW: `outRef`: valid during the call
    public paint(outRef: GizmoPrimitiveSink | null): void {
        if (outRef === null) {
            return;
        }
        const C = SimpleCorridorSample;
        const t: Vector3Dd[] = [];

        this.addTilesCenter(t, 0, false, 0);
        C.flush(outRef, t, C.FLOOR_COLOR);
        for (let i = 0; i < 4; i++) {
            this.addTilesLong(t, 90 * i, false, 0);
            C.flush(outRef, t, C.FLOOR_COLOR);
        }

        this.addTilesCenter(t, 0, true, this.height);
        C.flush(outRef, t, C.CEILING_COLOR);
        for (let i = 0; i < 4; i++) {
            this.addTilesLong(t, 90 * i, true, this.height);
            C.flush(outRef, t, C.CEILING_COLOR);
        }

        for (let i = 0; i < 4; i++) {
            this.addTilesWallA(t, 90 * i);
            C.flush(outRef, t, C.END_WALL_COLORS[i]!);
        }

        for (let i = 0; i < 4; i++) {
            this.addTilesWallB(t, 90 * i);
            C.flush(outRef, t, C.SIDE_WALL_COLOR);
            this.addTilesWallC(t, 90 * i);
            C.flush(outRef, t, C.SIDE_WALL_COLOR);
        }
    }

    /// BORROW: `outRef`: valid during the call
    private static flush(outRef: GizmoPrimitiveSink, t: Vector3Dd[], color: ColorRgb): void {
        outRef.addTriangles([...t], color, 1.0);
        t.length = 0;
    }

    private addTilesCenter(t: Vector3Dd[], rotZDeg: number, flipYZ: boolean, translateZ: number): void {
        const width = this.width;
        const da = width / this.widthTiles;
        const e = SimpleCorridorSample.ROOM_FLOOR_OFFSET;
        const s = this.interSpace / 2;

        for (let i = 0; i < this.widthTiles; i++) {
            const x = -width / 2 + i * da;
            for (let j = 0; j < this.widthTiles; j++) {
                const y = -width / 2 + j * da;
                SimpleCorridorSample.addQuad(
                    t,
                    x + s,
                    y + s,
                    -e,
                    x + da - s,
                    y + s,
                    -e,
                    x + da - s,
                    y + da - s,
                    -e,
                    x + s,
                    y + da - s,
                    -e,
                    rotZDeg,
                    flipYZ,
                    translateZ,
                );
            }
        }
    }

    private addTilesLong(t: Vector3Dd[], rotZDeg: number, flipYZ: boolean, translateZ: number): void {
        const width = this.width;
        const da = width / this.widthTiles;
        const db = this.length / this.lengthTiles;
        const e = SimpleCorridorSample.CORRIDOR_FLOOR_OFFSET;
        const s = this.interSpace / 2;

        for (let i = 0; i < this.lengthTiles; i++) {
            const x = -width / 2 - this.length + i * db;
            for (let j = 0; j < this.widthTiles; j++) {
                const y = -width / 2 + j * da;
                SimpleCorridorSample.addQuad(
                    t,
                    x + s,
                    y + s,
                    -e,
                    x + da - s,
                    y + s,
                    -e,
                    x + da - s,
                    y + da - s,
                    -e,
                    x + s,
                    y + da - s,
                    -e,
                    rotZDeg,
                    flipYZ,
                    translateZ,
                );
            }
        }
    }

    private addTilesWallA(t: Vector3Dd[], rotZDeg: number): void {
        const width = this.width;
        const da = width / this.widthTiles;
        const dc = this.height / this.heightTiles;
        const s = this.interSpace / 2;
        const x = -width / 2 - this.length;

        for (let i = 0; i < this.heightTiles; i++) {
            const z = i * dc;
            for (let j = 0; j < this.widthTiles; j++) {
                const y = -width / 2 + j * da;
                SimpleCorridorSample.addQuad(
                    t,
                    x,
                    y + s,
                    z + dc - s,
                    x,
                    y + s,
                    z + s,
                    x,
                    y + da - s,
                    z + s,
                    x,
                    y + da - s,
                    z + dc - s,
                    rotZDeg,
                    false,
                    0,
                );
            }
        }
    }

    private addTilesWallB(t: Vector3Dd[], rotZDeg: number): void {
        const width = this.width;
        const db = this.length / this.lengthTiles;
        const dc = this.height / this.heightTiles;
        const s = this.interSpace / 2;
        const x = -width / 2;

        for (let i = 0; i < this.heightTiles; i++) {
            const z = i * dc;
            for (let j = 0; j < this.lengthTiles; j++) {
                const y = width / 2 + j * db;
                SimpleCorridorSample.addQuad(
                    t,
                    x,
                    y + s,
                    z + dc - s,
                    x,
                    y + s,
                    z + s,
                    x,
                    y + db - s,
                    z + s,
                    x,
                    y + db - s,
                    z + dc - s,
                    rotZDeg,
                    false,
                    0,
                );
            }
        }
    }

    private addTilesWallC(t: Vector3Dd[], rotZDeg: number): void {
        const width = this.width;
        const db = this.length / this.lengthTiles;
        const dc = this.height / this.heightTiles;
        const s = this.interSpace / 2;
        const y = width / 2;

        for (let i = 0; i < this.lengthTiles; i++) {
            const x = -width / 2 - this.length + i * db;
            for (let j = 0; j < this.heightTiles; j++) {
                const z = j * dc;
                SimpleCorridorSample.addQuad(
                    t,
                    x + s,
                    y,
                    z + s,
                    x + db - s,
                    y,
                    z + s,
                    x + db - s,
                    y,
                    z + dc - s,
                    x + s,
                    y,
                    z + dc - s,
                    rotZDeg,
                    false,
                    0,
                );
            }
        }
    }

    /**
    Adds a quad as the triangles (1, 2, 3) and (1, 3, 4).
    */
    private static addQuad(
        t: Vector3Dd[],
        x1: number,
        y1: number,
        z1: number,
        x2: number,
        y2: number,
        z2: number,
        x3: number,
        y3: number,
        z3: number,
        x4: number,
        y4: number,
        z4: number,
        rotZDeg: number,
        flipYZ: boolean,
        translateZ: number,
    ): void {
        const place = SimpleCorridorSample.place;
        const p1 = place(x1, y1, z1, rotZDeg, flipYZ, translateZ);
        const p2 = place(x2, y2, z2, rotZDeg, flipYZ, translateZ);
        const p3 = place(x3, y3, z3, rotZDeg, flipYZ, translateZ);
        const p4 = place(x4, y4, z4, rotZDeg, flipYZ, translateZ);

        t.push(p1);
        t.push(p2);
        t.push(p3);
        t.push(p1);
        t.push(p3);
        t.push(p4);
    }

    /**
    @return the point turned 180 degrees around x (if flipYZ), then rotZDeg
    degrees around z, then raised translateZ along z
    */
    private static place(
        x: number,
        y: number,
        z: number,
        rotZDeg: number,
        flipYZ: boolean,
        translateZ: number,
    ): Vector3Dd {
        const ty = flipYZ ? -y : y;
        const tz = flipYZ ? -z : z;
        const angle = JavaMath.toRadians(rotZDeg);
        const cos = Math.cos(angle);
        const sin = Math.sin(angle);

        return new Vector3Dd(x * cos - ty * sin, x * sin + ty * cos, tz + translateZ);
    }
}
