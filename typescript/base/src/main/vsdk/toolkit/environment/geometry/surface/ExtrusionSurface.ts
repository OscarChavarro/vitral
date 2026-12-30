import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import type { Geometry } from "../Geometry.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { PolygonMesh } from "./PolygonMesh.js";
import { PolygonalSurface } from "./PolygonalSurface.js";
import type { PolyhedralBoundedSolid } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A cross section swept along a spine, as the VRML 97 `Extrusion` (6.18).

At each spine point i the cross section, a polyline in the XZ plane, is
scaled by scale i (x and z), rotated by orientation i (an axis and an
angle), and placed in the spine-aligned cross-section plane (SCP) of the
point:
- Y follows the spine: s(i + 1) - s(i - 1), or the first or last segment
at the ends of an open spine. A spine is closed when its first and last
points are the same; then both ends use s(1) - s(n - 2).
- Z is (s(i + 1) - s(i)) x (s(i - 1) - s(i)), the end points of an open
spine take the Z of their neighbour, a point where the spine is
straight takes the previous Z, and a Z opposite to the previous one is
reversed. Z is then made orthogonal to Y.
- X is Y x Z.
- On a straight spine, the SCP is the rotation of +Y to the direction of
the spine applied to the XYZ axes.

Consecutive cross sections are joined by quadrilaterals, each one the two
triangles split along its diagonal from (i, k) to (i + 1, k + 1), so the
surface is exact also when they are not planar. Optional caps close the
first (`beginCap`) and last (`endCap`) cross section with a polygon, which
may be concave; a closed cross section (first point = last) leaves out its
repeated point. With `ccw` true, the front of the faces looks out of a
counterclockwise cross section (seen from +Y) and the caps look along -Y
and +Y of their SCP.

Texture coordinates follow VRML: on the side, s goes from 0 to 1 along the
cross section and t along the spine, both by length; on the caps, the
bounding square of the cross section maps to [0, 1]. `convex`, `solid` and
`creaseAngle` (radians, not applied: the faces are shaded flat) are kept.

The surface indexes of a hit are: the side triangles, 2 per quadrilateral,
cross section by cross section; then the begin cap and the end cap.

The boundary representation joins the vertices of a closed cross section
and, when its first and last cross sections are on the same places, of a
closed spine: a closed spine and cross section, or an open spine with both
caps on a closed cross section, export a solid. VRML makes the caps also
on a closed spine; when joined, both caps are on the same place looking to
opposite sides, and the boundary representation leaves the pair out (the
surface keeps them for ray queries). The surface is immutable.
*/
export class ExtrusionSurface extends PolygonalSurface {
    private crossSection: ArrayList<Vector2Dd>;

    private spine: ArrayList<Vector3Dd>;

    private scales: ArrayList<Vector2Dd>;

    private orientationAxes: ArrayList<Vector3Dd>;

    private orientationAngles: ArrayList<number>;

    private beginCap: boolean;

    private endCap: boolean;

    private ccw: boolean;

    private convex: boolean;

    private solid: boolean;

    private creaseAngle: number;

    /**
    Points of every cross section, n x m, cross section by cross section.
    */
    private static computePoints(
        crossSection: ArrayList<Vector2Dd>,
        spine: ArrayList<Vector3Dd>,
        scales: ArrayList<Vector2Dd>,
        orientationAxes: ArrayList<Vector3Dd>,
        orientationAngles: ArrayList<number>,
    ): ArrayList<Vector3Dd> {
        let xs: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let ys: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let zs: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        ExtrusionSurface.computeFrames(spine, xs, ys, zs);
        let rotations: number =
            orientationAxes.size() < orientationAngles.size() ? orientationAxes.size() : orientationAngles.size();

        for (let i: number = 0; i < spine.size(); i++) {
            // One value for all the spine, or one per point (the last one for
            // the points beyond a shorter list)
            let scale: Vector2Dd =
                scales.size() === 0 ? new Vector2Dd(1, 1) : scales.get(i < scales.size() ? i : scales.size() - 1);
            let rotation: Matrix4x4d = new Matrix4x4d();
            if (rotations > 0) {
                let r: number = i < rotations ? i : rotations - 1;
                let axis: Vector3Dd = orientationAxes.get(r);
                if (axis.length() > 0) {
                    rotation = rotation.axisRotation(orientationAngles.get(r), axis.normalized());
                }
            }
            for (let k: number = 0; k < crossSection.size(); k++) {
                let c: Vector2Dd = crossSection.get(k);
                let q: Vector3Dd = rotation.multiply(new Vector3Dd(scale.x() * c.x(), 0, scale.y() * c.y()));
                points.add(
                    spine
                        .get(i)
                        .add(xs.get(i).multiply(q.x()))
                        .add(ys.get(i).multiply(q.y()))
                        .add(zs.get(i).multiply(q.z())),
                );
            }
        }
        return points;
    }

    /** The X, Y and Z axes of the SCP at each spine point. */
    private static computeFrames(
        spine: ArrayList<Vector3Dd>,
        xs: ArrayList<Vector3Dd>,
        ys: ArrayList<Vector3Dd>,
        zs: ArrayList<Vector3Dd>,
    ): void {
        let n: number = Math.trunc(spine.size());
        let closed: boolean = ExtrusionSurface.isClosed(spine);
        xs.clear();
        ys.clear();
        zs.clear();

        //- Y: the direction of the spine, from a neighbour where it is null ----
        let firstY: number = -1;
        for (let i: number = 0; i < n; i++) {
            let y: Vector3Dd = new Vector3Dd();
            if (n < 2) {
                y = new Vector3Dd(0, 0, 0);
            } else if (closed && (i === 0 || i === n - 1)) {
                y = spine.get(1).subtract(spine.get(n - 2));
            } else if (i === 0) {
                y = spine.get(1).subtract(spine.get(0));
            } else if (i === n - 1) {
                y = spine.get(n - 1).subtract(spine.get(n - 2));
            } else {
                y = spine.get(i + 1).subtract(spine.get(i - 1));
            }
            if (y.length() > 0 && firstY < 0) {
                firstY = i;
            }
            ys.add(y);
        }
        if (firstY < 0) {
            // Every spine point at the same place: the axes of the space
            for (let i: number = 0; i < n; i++) {
                xs.add(new Vector3Dd(1, 0, 0));
                ys.set(i, new Vector3Dd(0, 1, 0));
                zs.add(new Vector3Dd(0, 0, 1));
            }
            return;
        }
        let last: Vector3Dd = ys.get(firstY);
        for (let i: number = 0; i < n; i++) {
            if (ys.get(i).length() > 0) {
                last = ys.get(i);
            }
            ys.set(i, last.normalized());
        }

        //- Z: normal of the plane of the spine at each point -----------------
        for (let i: number = 0; i < n; i++) {
            let z: Vector3Dd = new Vector3Dd(0, 0, 0);
            if (closed && (i === 0 || i === n - 1)) {
                z = spine
                    .get(1)
                    .subtract(spine.get(0))
                    .crossProduct(spine.get(n - 2).subtract(spine.get(0)));
            } else if (i > 0 && i < n - 1) {
                z = spine
                    .get(i + 1)
                    .subtract(spine.get(i))
                    .crossProduct(spine.get(i - 1).subtract(spine.get(i)));
            }
            zs.add(z);
        }
        if (!closed && n > 2) {
            zs.set(0, zs.get(1));
            zs.set(n - 1, zs.get(n - 2));
        }
        let firstZ: number = -1;
        for (let i: number = 0; i < n && firstZ < 0; i++) {
            if (zs.get(i).length() > 0) {
                firstZ = i;
            }
        }

        if (firstZ < 0) {
            // A straight spine: +Y rotated to its direction
            let d: Vector3Dd = ys.get(firstY);
            let axis: Vector3Dd = new Vector3Dd(0, 1, 0).crossProduct(d);
            let r: Matrix4x4d = new Matrix4x4d();
            if (axis.length() > 0) {
                let cosine: number = d.y() < -1 ? -1 : d.y() > 1 ? 1 : d.y();
                r = r.axisRotation(JavaMath.acos(cosine), axis.normalized());
            } else if (d.y() < 0) {
                r = r.axisRotation(Math.PI, new Vector3Dd(1, 0, 0));
            }
            let x: Vector3Dd = r.multiply(new Vector3Dd(1, 0, 0));
            let y: Vector3Dd = r.multiply(new Vector3Dd(0, 1, 0));
            let z: Vector3Dd = r.multiply(new Vector3Dd(0, 0, 1));
            for (let i: number = 0; i < n; i++) {
                xs.add(x);
                ys.set(i, y);
                zs.set(i, z);
            }
            return;
        }

        let previous: Vector3Dd = zs.get(firstZ);
        for (let i: number = 0; i < n; i++) {
            let z: Vector3Dd = zs.get(i);
            if (!(z.length() > 0)) {
                z = previous;
            } else if (z.dotProduct(previous) < 0) {
                z = z.multiply(-1);
            }
            previous = z;
            // Orthogonal to Y; it already is where the spine bends
            let y: Vector3Dd = ys.get(i);
            let orthogonal: Vector3Dd = z.subtract(y.multiply(z.dotProduct(y)));
            if (orthogonal.length() > 0) {
                z = orthogonal;
            }
            z = z.normalized();
            zs.set(i, z);
            xs.add(y.crossProduct(z));
        }
    }

    private static isClosed(spine: ArrayList<Vector3Dd>): boolean {
        if (spine.size() < 3) {
            return false;
        }
        let first: Vector3Dd = spine.get(0);
        let last: Vector3Dd = spine.get(spine.size() - 1);
        return first.x() === last.x() && first.y() === last.y() && first.z() === last.z();
    }

    // C++ port note: an overload of isClosed there; both have the same
    // erasure here
    private static isClosedSection(crossSection: ArrayList<Vector2Dd>): boolean {
        if (crossSection.size() < 3) {
            return false;
        }
        let first: Vector2Dd = crossSection.get(0);
        let last: Vector2Dd = crossSection.get(crossSection.size() - 1);
        return first.x() === last.x() && first.y() === last.y();
    }

    /**
    Vertex index map: each point (i, k) of the grid to its vertex. With
    `welded` the repeated points of a closed cross section and of a closed
    spine (when on the same places) share a vertex.
    */
    private static vertexMap(
        points: ArrayList<Vector3Dd>,
        n: number,
        m: number,
        welded: boolean,
        closedSpine: boolean,
        closedSection: boolean,
    ): ArrayList<number> {
        let map: ArrayList<number> = new ArrayList<number>();
        let weldSection: boolean = welded && closedSection;
        let weldSpine: boolean = welded && closedSpine && n > 1;
        for (let k: number = 0; weldSpine && k < m; k++) {
            let a: Vector3Dd = points.get(k);
            let b: Vector3Dd = points.get((n - 1) * m + k);
            weldSpine = a.subtract(b).length() <= 1.0e-9 * (1.0 + a.length());
        }
        let columns: number = weldSection ? m - 1 : m;
        for (let i: number = 0; i < n; i++) {
            for (let k: number = 0; k < m; k++) {
                let row: number = weldSpine && i === n - 1 ? 0 : i;
                let column: number = weldSection && k === m - 1 ? 0 : k;
                map.add(welded ? row * columns + column : i * m + k);
            }
        }
        return map;
    }

    /**
    Side triangles and caps over the grid points, through `map`.
    */
    private static buildFaces(
        n: number,
        m: number,
        map: ArrayList<number>,
        capMap: ArrayList<number>,
        closedSection: boolean,
        beginCap: boolean,
        endCap: boolean,
        ccw: boolean,
    ): ArrayList<ArrayList<number>> {
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        for (let i: number = 0; i + 1 < n; i++) {
            for (let k: number = 0; k + 1 < m; k++) {
                // a, b, c, d looks out of a counterclockwise cross section
                let a: number = map.get(i * m + k);
                let b: number = map.get(i * m + k + 1);
                let c: number = map.get((i + 1) * m + k + 1);
                let d: number = map.get((i + 1) * m + k);
                let first: Int32Array = new Int32Array([a, b, c]);
                let second: Int32Array = new Int32Array([a, c, d]);
                let t1: ArrayList<number> = new ArrayList<number>();
                let t2: ArrayList<number> = new ArrayList<number>();
                for (let j: number = 0; j < 3; j++) {
                    t1.add(ccw ? first[j]! : first[2 - j]!);
                    t2.add(ccw ? second[j]! : second[2 - j]!);
                }
                faces.add(t1);
                faces.add(t2);
            }
        }
        let capSize: number = closedSection ? m - 1 : m;
        if (n < 1 || capSize < 3) {
            return faces;
        }
        // In cross section order a cap looks along +Y of its SCP
        for (let cap: number = 0; cap < 2; cap++) {
            if ((cap === 0 && !beginCap) || (cap === 1 && !endCap)) {
                continue;
            }
            let alongY: boolean = (cap === 1) === ccw;
            let polygon: ArrayList<number> = new ArrayList<number>();
            for (let j: number = 0; j < capSize; j++) {
                let k: number = alongY ? j : capSize - 1 - j;
                polygon.add(capMap.get(cap * capSize + k));
            }
            faces.add(polygon);
        }
        return faces;
    }

    private static buildMesh(
        crossSection: ArrayList<Vector2Dd>,
        spine: ArrayList<Vector3Dd>,
        scales: ArrayList<Vector2Dd>,
        orientationAxes: ArrayList<Vector3Dd>,
        orientationAngles: ArrayList<number>,
        beginCap: boolean,
        endCap: boolean,
        ccw: boolean,
        convex: boolean,
    ): PolygonMesh {
        let positions: ArrayList<Vector3Dd> = ExtrusionSurface.computePoints(
            crossSection,
            spine,
            scales,
            orientationAxes,
            orientationAngles,
        );
        let n: number = Math.trunc(spine.size());
        let m: number = Math.trunc(crossSection.size());
        let closedSection: boolean = ExtrusionSurface.isClosedSection(crossSection);
        let map: ArrayList<number> = ExtrusionSurface.vertexMap(positions, n, m, false, false, false);

        //- Side texture coordinates, by length -----------------------------------
        let s: ArrayList<number> = new ArrayList<number>();
        let t: ArrayList<number> = new ArrayList<number>();
        s.add(0.0);
        t.add(0.0);
        for (let k: number = 1; k < m; k++) {
            s.add(
                s.get(k - 1) +
                    crossSection
                        .get(k)
                        .subtract(crossSection.get(k - 1))
                        .length(),
            );
        }
        for (let i: number = 1; i < n; i++) {
            t.add(
                t.get(i - 1) +
                    spine
                        .get(i)
                        .subtract(spine.get(i - 1))
                        .length(),
            );
        }
        let uvs: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        for (let i: number = 0; i < n; i++) {
            for (let k: number = 0; k < m; k++) {
                let sk: number = s.get(m - 1) > 0 ? s.get(k) / s.get(m - 1) : 0;
                let ti: number = t.get(n - 1) > 0 ? t.get(i) / t.get(n - 1) : 0;
                uvs.add(new Vector2Dd(sk, ti));
            }
        }

        //- Caps: their own vertices, mapped from the bounding square ---------------
        let capMap: ArrayList<number> = new ArrayList<number>();
        let capSize: number = closedSection ? m - 1 : m;
        if (n > 0 && capSize >= 3) {
            let minX: number = crossSection.get(0).x();
            let minZ: number = crossSection.get(0).y();
            let maxX: number = minX;
            let maxZ: number = minZ;
            for (let k: number = 0; k < capSize; k++) {
                minX = JavaMath.min(minX, crossSection.get(k).x());
                maxX = JavaMath.max(maxX, crossSection.get(k).x());
                minZ = JavaMath.min(minZ, crossSection.get(k).y());
                maxZ = JavaMath.max(maxZ, crossSection.get(k).y());
            }
            let size: number = JavaMath.max(maxX - minX, maxZ - minZ);
            size = size > 0 ? size : 1.0;
            for (let cap: number = 0; cap < 2; cap++) {
                let row: number = cap === 0 ? 0 : n - 1;
                for (let k: number = 0; k < capSize; k++) {
                    capMap.add(Math.trunc(positions.size()));
                    positions.add(positions.get(row * m + k));
                    uvs.add(
                        new Vector2Dd((crossSection.get(k).x() - minX) / size, (crossSection.get(k).y() - minZ) / size),
                    );
                }
            }
        }
        let faces: ArrayList<ArrayList<number>> = ExtrusionSurface.buildFaces(
            n,
            m,
            map,
            capMap,
            closedSection,
            beginCap,
            endCap,
            ccw,
        );
        return new PolygonMesh(
            positions,
            faces,
            new ArrayList<Vector3Dd>(),
            new ArrayList<ColorRgb>(),
            uvs,
            convex,
            false,
            0.0,
        );
    }

    /**
    `scales` and `orientations` give one value for all the spine, or one
    per spine point; empty means 1 1 and no rotation. The defaults of VRML
    97 are a unit square [1 1, 1 -1, -1 -1, -1 1, 1 1] along the spine
    [0 0 0, 0 1 0], with both caps, `ccw`, `convex` and `solid` true and
    crease angle 0.
    */
    public constructor(
        crossSection: ArrayList<Vector2Dd>,
        spine: ArrayList<Vector3Dd>,
        scales: ArrayList<Vector2Dd>,
        orientationAxes: ArrayList<Vector3Dd>,
        orientationAngles: ArrayList<number>,
        beginCap: boolean,
        endCap: boolean,
        ccw: boolean,
        convex: boolean,
        solid: boolean,
        creaseAngle: number,
    ) {
        super(
            ExtrusionSurface.buildMesh(
                crossSection,
                spine,
                scales,
                orientationAxes,
                orientationAngles,
                beginCap,
                endCap,
                ccw,
                convex,
            ),
        );
        this.crossSection = new ArrayList<Vector2Dd>(crossSection);
        this.spine = new ArrayList<Vector3Dd>(spine);
        this.scales = new ArrayList<Vector2Dd>(scales);
        this.orientationAxes = new ArrayList<Vector3Dd>(orientationAxes);
        this.orientationAngles = new ArrayList<number>(orientationAngles);
        this.beginCap = beginCap;
        this.endCap = endCap;
        this.ccw = ccw;
        this.convex = convex;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
    }

    public getCrossSection(): ArrayList<Vector2Dd> {
        return this.crossSection;
    }

    public getSpine(): ArrayList<Vector3Dd> {
        return this.spine;
    }

    public getScales(): ArrayList<Vector2Dd> {
        return this.scales;
    }

    public getOrientationAxes(): ArrayList<Vector3Dd> {
        return this.orientationAxes;
    }

    public getOrientationAngles(): ArrayList<number> {
        return this.orientationAngles;
    }

    public hasBeginCap(): boolean {
        return this.beginCap;
    }

    public hasEndCap(): boolean {
        return this.endCap;
    }

    public isCcw(): boolean {
        return this.ccw;
    }

    public isConvex(): boolean {
        return this.convex;
    }

    public isSolid(): boolean {
        return this.solid;
    }

    public getCreaseAngle(): number {
        return this.creaseAngle;
    }

    /// OWN (return): new object; the caller owns it
    public override copyGeometry(): Geometry {
        return new ExtrusionSurface(
            this.crossSection,
            this.spine,
            this.scales,
            this.orientationAxes,
            this.orientationAngles,
            this.beginCap,
            this.endCap,
            this.ccw,
            this.convex,
            this.solid,
            this.creaseAngle,
        );
    }

    /**
    @return the boundary representation, with the repeated points joined
    (see the class), owned by the caller, or nullptr when the faces are
    degenerate or do not make an oriented 2-manifold
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public override exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        let points: ArrayList<Vector3Dd> = ExtrusionSurface.computePoints(
            this.crossSection,
            this.spine,
            this.scales,
            this.orientationAxes,
            this.orientationAngles,
        );
        let n: number = Math.trunc(this.spine.size());
        let m: number = Math.trunc(this.crossSection.size());
        let closedSection: boolean = ExtrusionSurface.isClosedSection(this.crossSection);
        let map: ArrayList<number> = ExtrusionSurface.vertexMap(
            points,
            n,
            m,
            true,
            ExtrusionSurface.isClosed(this.spine),
            closedSection,
        );
        let count: number = 0;
        for (let v: number = 0; v < map.size(); v++) {
            count = map.get(v) + 1 > count ? map.get(v) + 1 : count;
        }
        let positions: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let filled: ArrayList<boolean> = new ArrayList<boolean>();
        for (let v: number = 0; v < count; v++) {
            positions.add(new Vector3Dd());
            filled.add(false);
        }
        for (let v: number = 0; v < map.size(); v++) {
            if (!filled.get(map.get(v))) {
                positions.set(map.get(v), points.get(v));
                filled.set(map.get(v), true);
            }
        }
        // The caps share the vertices of the first and last cross sections
        let capMap: ArrayList<number> = new ArrayList<number>();
        let capSize: number = closedSection ? m - 1 : m;
        for (let cap: number = 0; n > 0 && cap < 2; cap++) {
            for (let k: number = 0; k < capSize; k++) {
                capMap.add(map.get((cap === 0 ? 0 : n - 1) * m + k));
            }
        }
        // On a joined closed spine both caps are on the same place, looking to
        // opposite sides: they cancel out
        let joinedSpine: boolean = n > 1 && map.get((n - 1) * m) === map.get(0);
        let caps: boolean = !(joinedSpine && this.beginCap && this.endCap);
        let welded: PolygonMesh = new PolygonMesh(
            positions,
            ExtrusionSurface.buildFaces(
                n,
                m,
                map,
                capMap,
                closedSection,
                caps && this.beginCap,
                caps && this.endCap,
                this.ccw,
            ),
        );
        return welded.exportToPolyhedralBoundedSolid();
    }
}
