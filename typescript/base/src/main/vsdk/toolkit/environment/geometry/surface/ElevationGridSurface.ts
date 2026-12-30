import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import type { Geometry } from "../Geometry.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import { PolygonMesh } from "./PolygonMesh.js";
import { PolygonalSurface } from "./PolygonalSurface.js";
import { RayHit } from "../element/RayHit.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A height field as a surface, as the VRML 97 `ElevationGrid` (6.17): a grid
of `xDimension` x `zDimension` points where point (i, j) is at
(i * xSpacing, height[i + j * xDimension], j * zSpacing). VITRAL's
`HeightFieldSolid`, by contrast, is the solid block below a height field.

Each grid cell (i, j)-(i + 1, j + 1) is the pair of triangles split along
its diagonal from (i + 1, j) to (i, j + 1), as in `HeightFieldSolid`: the
surface is exact for any heights, also where the four corners are not on a
plane. With `ccw` true the front of the surface looks at +Y.

Optional data, kept as given:
- normals per point or per cell (`normalPerVertex`); per point they are
interpolated over each triangle, per cell they are constant;
- colors per point or per cell (`colorPerVertex`);
- texture coordinates per point; without them, s goes from 0 to 1 along
+X and t from 0 to 1 along +Z;
- `solid` and `creaseAngle` (radians, not applied: without normals the
triangles are shaded flat).

The surface index of a hit is 2 * (i + j * (xDimension - 1)) for the
triangle at (i, j) and that plus 1 for the one at (i + 1, j + 1).

It is valid when the lists have the sizes of the grid; an invalid one has
no polygons and indeterminate bounds. Grids with fewer than 2 points along
a side have no polygons. The surface is immutable.
*/
export class ElevationGridSurface extends PolygonalSurface {
    private xDimension!: number;

    private zDimension!: number;

    private xSpacing!: number;

    private zSpacing!: number;

    private heights!: ArrayList<number>;

    private normals!: ArrayList<Vector3Dd>;

    private normalPerVertex!: boolean;

    private colors!: ArrayList<ColorRgb>;

    private colorPerVertex!: boolean;

    private textureCoordinates!: ArrayList<Vector2Dd>;

    private ccw!: boolean;

    private solid!: boolean;

    private creaseAngle!: number;

    private static isValid(
        xDimension: number,
        zDimension: number,
        heights: ArrayList<number>,
        normals: ArrayList<Vector3Dd>,
        normalPerVertex: boolean,
        colors: ArrayList<ColorRgb>,
        colorPerVertex: boolean,
        textureCoordinates: ArrayList<Vector2Dd>,
    ): boolean {
        if (xDimension < 0 || zDimension < 0) {
            return false;
        }
        let points: number = xDimension * zDimension;
        let cells: number = xDimension > 1 && zDimension > 1 ? (xDimension - 1) * (zDimension - 1) : 0;
        return (
            heights.size() === points &&
            (normals.size() === 0 || normals.size() === (normalPerVertex ? points : cells)) &&
            (colors.size() === 0 || colors.size() === (colorPerVertex ? points : cells)) &&
            (textureCoordinates.size() === 0 || textureCoordinates.size() === points)
        );
    }

    private static buildMesh(
        xDimension: number,
        zDimension: number,
        xSpacing: number,
        zSpacing: number,
        heights: ArrayList<number>,
        normals: ArrayList<Vector3Dd>,
        normalPerVertex: boolean,
        colors: ArrayList<ColorRgb>,
        colorPerVertex: boolean,
        textureCoordinates: ArrayList<Vector2Dd>,
        ccw: boolean,
    ): PolygonMesh {
        let positions: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let triangles: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let pointNormals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let pointTextureCoordinates: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        if (
            !ElevationGridSurface.isValid(
                xDimension,
                zDimension,
                heights,
                normals,
                normalPerVertex,
                colors,
                colorPerVertex,
                textureCoordinates,
            )
        ) {
            return new PolygonMesh(positions, triangles);
        }
        for (let j: number = 0; j < zDimension; j++) {
            for (let i: number = 0; i < xDimension; i++) {
                let k: number = i + j * xDimension;
                positions.add(new Vector3Dd(i * xSpacing, heights.get(k), j * zSpacing));
                if (textureCoordinates.size() > 0) {
                    pointTextureCoordinates.add(textureCoordinates.get(k));
                } else {
                    pointTextureCoordinates.add(
                        new Vector2Dd(
                            xDimension > 1 ? i / (xDimension - 1) : 0,
                            zDimension > 1 ? j / (zDimension - 1) : 0,
                        ),
                    );
                }
                if (normals.size() > 0 && normalPerVertex) {
                    pointNormals.add(normals.get(k));
                }
            }
        }
        for (let j: number = 0; j + 1 < zDimension; j++) {
            for (let i: number = 0; i + 1 < xDimension; i++) {
                // Corners a = (i, j), b = (i, j + 1), c = (i + 1, j + 1),
                // d = (i + 1, j): a, b, c, d is counterclockwise seen from +Y
                let a: number = i + j * xDimension;
                let b: number = a + xDimension;
                let c: number = b + 1;
                let d: number = a + 1;
                let first: Int32Array = new Int32Array([a, b, d]);
                let second: Int32Array = new Int32Array([b, c, d]);
                let t1: ArrayList<number> = new ArrayList<number>();
                let t2: ArrayList<number> = new ArrayList<number>();
                for (let k: number = 0; k < 3; k++) {
                    t1.add(ccw ? first[k]! : first[2 - k]!);
                    t2.add(ccw ? second[k]! : second[2 - k]!);
                }
                triangles.add(t1);
                triangles.add(t2);
            }
        }
        return new PolygonMesh(
            positions,
            triangles,
            pointNormals,
            new ArrayList<ColorRgb>(),
            pointTextureCoordinates,
            true,
            false,
            0.0,
        );
    }

    /** The normal of the cell, when the normals are given per cell. */
    /// BORROW: `hitRef`: valid during the call
    protected override refineDetail(face: number, normalReversed: boolean, hitRef: RayHit): void {
        if (this.normals.size() === 0 || this.normalPerVertex || !hitRef.needsNormal()) {
            return;
        }
        let normal: Vector3Dd = this.normals.get(Math.trunc(face / 2));
        if (normal.length() > 0) {
            normal = normal.normalized();
            hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
            hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
        }
    }

    /**
    A grid without optional data, `ccw` and `solid` true, crease angle 0
    (the defaults of VRML 97).
    */
    public constructor(
        xDimension: number,
        zDimension: number,
        xSpacing: number,
        zSpacing: number,
        heights: ArrayList<number>,
        normals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>(),
        normalPerVertex: boolean = true,
        colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>(),
        colorPerVertex: boolean = true,
        textureCoordinates: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>(),
        ccw: boolean = true,
        solid: boolean = true,
        creaseAngle: number = 0.0,
    ) {
        super(
            ElevationGridSurface.buildMesh(
                xDimension,
                zDimension,
                xSpacing,
                zSpacing,
                heights,
                normals,
                normalPerVertex,
                colors,
                colorPerVertex,
                textureCoordinates,
                ccw,
            ),
        );
        this.xDimension = xDimension;
        this.zDimension = zDimension;
        this.xSpacing = xSpacing;
        this.zSpacing = zSpacing;
        this.heights = new ArrayList<number>(heights);
        this.normals = new ArrayList<Vector3Dd>(normals);
        this.normalPerVertex = normalPerVertex;
        this.colors = new ArrayList<ColorRgb>(colors);
        this.colorPerVertex = colorPerVertex;
        this.textureCoordinates = new ArrayList<Vector2Dd>(textureCoordinates);
        this.ccw = ccw;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
    }

    public getXDimension(): number {
        return this.xDimension;
    }

    public getZDimension(): number {
        return this.zDimension;
    }

    public getXSpacing(): number {
        return this.xSpacing;
    }

    public getZSpacing(): number {
        return this.zSpacing;
    }

    /** @return the height of point (i, j) */
    public getHeight(i: number, j: number): number {
        return this.heights.get(i + j * this.xDimension);
    }

    public getHeights(): ArrayList<number> {
        return this.heights;
    }

    public getNormals(): ArrayList<Vector3Dd> {
        return this.normals;
    }

    public isNormalPerVertex(): boolean {
        return this.normalPerVertex;
    }

    public getColors(): ArrayList<ColorRgb> {
        return this.colors;
    }

    public isColorPerVertex(): boolean {
        return this.colorPerVertex;
    }

    public getTextureCoordinates(): ArrayList<Vector2Dd> {
        return this.textureCoordinates;
    }

    public isCcw(): boolean {
        return this.ccw;
    }

    public isSolid(): boolean {
        return this.solid;
    }

    public getCreaseAngle(): number {
        return this.creaseAngle;
    }

    public isValid(): boolean {
        return ElevationGridSurface.isValid(
            this.xDimension,
            this.zDimension,
            this.heights,
            this.normals,
            this.normalPerVertex,
            this.colors,
            this.colorPerVertex,
            this.textureCoordinates,
        );
    }

    /// OWN (return): new object; the caller owns it
    public override copyGeometry(): Geometry {
        return new ElevationGridSurface(
            this.xDimension,
            this.zDimension,
            this.xSpacing,
            this.zSpacing,
            this.heights,
            this.normals,
            this.normalPerVertex,
            this.colors,
            this.colorPerVertex,
            this.textureCoordinates,
            this.ccw,
            this.solid,
            this.creaseAngle,
        );
    }

    public override getBounds(result: GeometryBounds): void {
        if (!this.isValid()) {
            result.setIndeterminate();
            return;
        }
        super.getBounds(result);
    }
}
