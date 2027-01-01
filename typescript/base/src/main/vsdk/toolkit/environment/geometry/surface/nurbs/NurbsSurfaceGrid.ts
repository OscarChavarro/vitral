import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { RangedArrayOfDoubles } from "../../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../../common/dataStructures/RangedArrayOfInts.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolygonMesh } from "../PolygonMesh.js";
import type { PolyhedralBoundedSolid } from "../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
// Only the type: `NurbsSurface` imports this module
import type { NurbsSurface } from "./NurbsSurface.js";
import { SurfaceGridSampler } from "./SurfaceGridSampler.js";

/// Distance between points on the same place, as a fraction of the diagonal of the box
const RELATIVE_COINCIDENCE = 1.0e-9;

/**
Points and normals of a complete NURBS surface on lines of constant u and v,
as close as its curvature needs (see `SurfaceGridSampler`). It is what the
surface is drawn with, and the vertices of its boundary representation.

It keeps nothing of the surface.
*/
export class NurbsSurfaceGrid {
    /// Largest angle that the normal turns between two lines, in radians: 10 degrees
    public static readonly ANGULAR_DEFLECTION = 0.17453292519943295;
    /// Largest distance to the surface, as a fraction of the diagonal of its box
    public static readonly RELATIVE_DEFLECTION = 0.002;

    private readonly uParameters: ArrayList<number>;
    private readonly vParameters: ArrayList<number>;
    private readonly points = new ArrayList<Vector3Dd>();
    private readonly normals = new ArrayList<Vector3Dd>();
    /// Points closer than this are on the same place
    private readonly coincidenceDistance: number;

    /**
    Throws IllegalArgumentException if a deflection is not positive.
    */
    /// BORROW: `surfaceRef`: valid during the call
    public constructor(
        surfaceRef: NurbsSurface,
        angularDeflection: number = NurbsSurfaceGrid.ANGULAR_DEFLECTION,
        relativeDeflection: number = NurbsSurfaceGrid.RELATIVE_DEFLECTION,
    ) {
        if (!(angularDeflection > 0.0) || !(relativeDeflection > 0.0)) {
            throw new IllegalArgumentException("NurbsSurfaceGrid: the deflections must be positive");
        }
        const minMax = surfaceRef.getMinMax();
        const size = new Vector3Dd(minMax[3]! - minMax[0]!, minMax[4]! - minMax[1]!, minMax[5]! - minMax[2]!).length();
        this.coincidenceDistance = RELATIVE_COINCIDENCE * size;

        const uFirst = new Float64Array(1);
        const uLast = new Float64Array(1);
        const vFirst = new Float64Array(1);
        const vLast = new Float64Array(1);
        surfaceRef.computeBounds(uFirst, uLast, vFirst, vLast);
        const sampler = new SurfaceGridSampler(surfaceRef, angularDeflection, relativeDeflection * size);
        sampler.setRange(uFirst[0]!, uLast[0]!, vFirst[0]!, vLast[0]!);
        sampler.divide(
            NurbsSurfaceGrid.findCorners(
                surfaceRef.getUKnots(),
                surfaceRef.getUMultiplicities(),
                surfaceRef.getUDegree(),
            ),
            NurbsSurfaceGrid.findCorners(
                surfaceRef.getVKnots(),
                surfaceRef.getVMultiplicities(),
                surfaceRef.getVDegree(),
            ),
        );
        sampler.refineCells();

        this.uParameters = sampler.getULines();
        this.vParameters = sampler.getVLines();
        for (let i = 0; i < this.uParameters.size(); i++) {
            for (let j = 0; j < this.vParameters.size(); j++) {
                this.points.add(surfaceRef.evaluatePoint(this.uParameters.get(i), this.vParameters.get(j)));
                this.normals.add(sampler.evaluateNormal(this.uParameters.get(i), this.vParameters.get(j)));
            }
        }
    }

    /// Lines of constant u, at least 2
    public getUCount(): number {
        return this.uParameters.size();
    }

    /// Lines of constant v, at least 2
    public getVCount(): number {
        return this.vParameters.size();
    }

    public getUParameter(uIndex: number): number {
        return this.uParameters.get(uIndex);
    }

    public getVParameter(vIndex: number): number {
        return this.vParameters.get(vIndex);
    }

    public getPoint(uIndex: number, vIndex: number): Vector3Dd {
        return this.points.get(this.indexOf(uIndex, vIndex));
    }

    /// Unit normal, in the direction of the derivative in u by the one in v
    public getNormal(uIndex: number, vIndex: number): Vector3Dd {
        return this.normals.get(this.indexOf(uIndex, vIndex));
    }

    /**
    Builds the boundary representation of the surface, with two triangles per
    cell. Points of opposite borders on the same place are one vertex, and so
    are all the ones of a border that is a point (the pole of a sphere):
      - A surface without border (a sphere, a torus) is a solid, with its
        faces counterclockwise from the exterior.
      - Any other one is a lamina: two sheets on the same place joined at the
        border, as in `PolygonMesh.exportToPolyhedralBoundedSolid`.
    @return a new solid, or null if the triangles do not make an oriented
    2-manifold (a surface that is a line, or folded on itself)
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public createPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        const vertices = new ArrayList<number>();
        const positions = new ArrayList<Vector3Dd>();
        this.assignVertices(vertices, positions);

        const faces = new ArrayList<ArrayList<number>>();
        for (let i = 0; i + 1 < this.getUCount(); i++) {
            for (let j = 0; j + 1 < this.getVCount(); j++) {
                const origin = vertices.get(this.indexOf(i, j));
                const opposite = vertices.get(this.indexOf(i + 1, j + 1));
                NurbsSurfaceGrid.addTriangle(faces, origin, vertices.get(this.indexOf(i + 1, j)), opposite);
                NurbsSurfaceGrid.addTriangle(faces, origin, opposite, vertices.get(this.indexOf(i, j + 1)));
            }
        }
        if (faces.size() === 0) {
            return null;
        }
        if (
            !NurbsSurfaceGrid.hasBorder(faces, positions.size()) &&
            NurbsSurfaceGrid.calculateVolume(positions, faces) < 0.0
        ) {
            for (const face of faces) {
                const second = face.get(1);
                face.set(1, face.get(2));
                face.set(2, second);
            }
        }
        return new PolygonMesh(positions, faces).exportToPolyhedralBoundedSolid();
    }

    private indexOf(uIndex: number, vIndex: number): number {
        return uIndex * this.vParameters.size() + vIndex;
    }

    /**
    @return knots where the first derivative may not be continuous
    */
    private static findCorners(
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts,
        degree: number,
    ): ArrayList<number> {
        const result = new ArrayList<number>();
        for (let i = knots.getLower(); i <= knots.getUpper(); i++) {
            if (multiplicities.getValue(i) >= degree) {
                result.add(knots.getValue(i));
            }
        }
        return result;
    }

    /**
    @return true if all the points of a line of the grid are on the same place
    */
    private isLineCollapsed(constantU: boolean, lineIndex: number): boolean {
        const count = constantU ? this.getVCount() : this.getUCount();
        const first = constantU ? this.getPoint(lineIndex, 0) : this.getPoint(0, lineIndex);
        for (let k = 1; k < count; k++) {
            const point = constantU ? this.getPoint(lineIndex, k) : this.getPoint(k, lineIndex);
            if (point.distance(first) > this.coincidenceDistance) {
                return false;
            }
        }
        return true;
    }

    /**
    @return true if the first line and the last one are on the same place
    */
    private areBordersJoined(constantU: boolean): boolean {
        const count = constantU ? this.getVCount() : this.getUCount();
        for (let k = 0; k < count; k++) {
            const first = constantU ? this.getPoint(0, k) : this.getPoint(k, 0);
            const last = constantU ? this.getPoint(this.getUCount() - 1, k) : this.getPoint(k, this.getVCount() - 1);
            if (first.distance(last) > this.coincidenceDistance) {
                return false;
            }
        }
        return true;
    }

    /**
    @param outVertices receives the vertex of each point of the grid
    @param outPositions receives the positions of the vertices
    */
    private assignVertices(outVertices: ArrayList<number>, outPositions: ArrayList<Vector3Dd>): void {
        const uLast = this.getUCount() - 1;
        const vLast = this.getVCount() - 1;
        const uJoined = this.areBordersJoined(true);
        const vJoined = this.areBordersJoined(false);
        const uFirstCollapsed = this.isLineCollapsed(true, 0);
        const uLastCollapsed = this.isLineCollapsed(true, uLast);
        const vFirstCollapsed = this.isLineCollapsed(false, 0);
        const vLastCollapsed = this.isLineCollapsed(false, vLast);
        for (let i = 0; i <= uLast; i++) {
            for (let j = 0; j <= vLast; j++) {
                // The point of the grid, not after this one, that has the same vertex
                let uSame = uJoined && i === uLast ? 0 : i;
                let vSame = vJoined && j === vLast ? 0 : j;
                if ((uSame === 0 && uFirstCollapsed) || (uSame === uLast && uLastCollapsed)) {
                    vSame = 0;
                }
                if ((vSame === 0 && vFirstCollapsed) || (vSame === vLast && vLastCollapsed)) {
                    uSame = 0;
                }
                if (uSame !== i || vSame !== j) {
                    outVertices.add(outVertices.get(this.indexOf(uSame, vSame)));
                    continue;
                }
                outVertices.add(outPositions.size());
                outPositions.add(this.getPoint(i, j));
            }
        }
    }

    /**
    Adds a triangle, unless two of its vertices are the same one.
    */
    private static addTriangle(
        faces: ArrayList<ArrayList<number>>,
        first: number,
        second: number,
        third: number,
    ): void {
        if (first === second || second === third || third === first) {
            return;
        }
        faces.add(new ArrayList<number>([first, second, third]));
    }

    /**
    @return true if a side of a triangle has no triangle at the other side
    */
    private static hasBorder(faces: ArrayList<ArrayList<number>>, vertexCount: number): boolean {
        // Java HashSet<Long>, only used to test membership
        const sides = new Set<number>();
        for (const face of faces) {
            for (let k = 0; k < 3; k++) {
                sides.add(face.get(k) * vertexCount + face.get((k + 1) % 3));
            }
        }
        for (const face of faces) {
            for (let k = 0; k < 3; k++) {
                if (!sides.has(face.get((k + 1) % 3) * vertexCount + face.get(k))) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
    @return volume inside of closed faces, negative if their exterior is
    inside
    */
    private static calculateVolume(positions: ArrayList<Vector3Dd>, faces: ArrayList<ArrayList<number>>): number {
        const origin = positions.get(0);
        let volume = 0.0;
        for (const face of faces) {
            const first = positions.get(face.get(0)).subtract(origin);
            const second = positions.get(face.get(1)).subtract(origin);
            const third = positions.get(face.get(2)).subtract(origin);
            volume += first.dotProduct(second.crossProduct(third)) / 6.0;
        }
        return volume;
    }
}
