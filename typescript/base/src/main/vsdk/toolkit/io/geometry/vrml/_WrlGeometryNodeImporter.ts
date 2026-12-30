import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Double } from "../../../../../java/lang/Double.js";
import { ElevationGridSurface } from "../../../environment/geometry/surface/ElevationGridSurface.js";
import { ExtrusionSurface } from "../../../environment/geometry/surface/ExtrusionSurface.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { PointCloud } from "../../../environment/geometry/point/PointCloud.js";
import { PolygonMesh } from "../../../environment/geometry/surface/PolygonMesh.js";
import { PolylineSet } from "../../../environment/geometry/curve/PolylineSet.js";
import { QuadMesh } from "../../../environment/geometry/surface/QuadMesh.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNode } from "./WrlNode.js";

/**
Converts the geometry nodes of VRML 97 that have no VITRAL primitive to the
VITRAL geometry that keeps them as they are. Package-internal helper of
`WrlSceneImporter`; each method adds to `lossesRef` what it leaves out.

`IndexedFaceSet` (6.23) becomes a mesh, without splitting its faces into
triangles:
- all faces triangles: a `TriangleMesh`;
- all faces quadrilaterals: a `QuadMesh`;
- otherwise a `PolygonMesh`, which also keeps `convex`, `solid` and
`creaseAngle`.

Faces are read from `coordIndex`, ended by -1 (the last one may not be).
`ccw FALSE` reverses them, so VITRAL's faces are always counterclockwise seen
from their front. Faces with fewer than 3 vertices or indexes out of range
are dropped and reported.

Normals, colors and texture coordinates are taken per vertex or per face, as
`normalPerVertex`, `colorPerVertex` and their index fields say. A VITRAL
vertex has one value of each, so a point of the file whose corners have
different values is split in several vertices; the first one keeps the
index of the point and the others are added at the end. Without splits the
mesh has exactly the points of the file, used or not, in their order.

`ElevationGrid` (6.17) becomes an `ElevationGridSurface` and `Extrusion`
(6.18) an `ExtrusionSurface`, with all their fields.

`IndexedLineSet` (6.24) becomes a `PolylineSet` and `PointSet` (6.36) a
`PointCloud`. Their colors are read as the faces' (a polyline takes the
place of a face), splitting points as needed. VRML lines and points have
no thickness; for ray queries they take a pick radius of
`PICK_RADIUS_FRACTION` of the diagonal of their points' bounding box (or
that many units when the points are all at one place).
*/
export class _WrlGeometryNodeImporter {
    /**
    @param lossesRef where to add what the conversion leaves out
    @return the mesh, owned by the caller, or nullptr when the node has no
    valid face
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static importFaceSet(nodeRef: WrlNode, lossesRef: ArrayList<string>): Geometry | null {
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this function
        let coordinateRef: WrlNode | null = _WrlGeometryNodeImporter.nodeOf(nodeRef, "coord");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this function
        let normalRef: WrlNode | null = _WrlGeometryNodeImporter.nodeOf(nodeRef, "normal");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this function
        let colorRef: WrlNode | null = _WrlGeometryNodeImporter.nodeOf(nodeRef, "color");
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this function
        let texCoordRef: WrlNode | null = _WrlGeometryNodeImporter.nodeOf(nodeRef, "texCoord");
        let points: ArrayList<number> = _WrlGeometryNodeImporter.numbersOf(coordinateRef!, "point");
        let normalValues: ArrayList<number> = _WrlGeometryNodeImporter.numbersOf(normalRef!, "vector");
        let colorValues: ArrayList<number> = _WrlGeometryNodeImporter.numbersOf(colorRef!, "color");
        let uvValues: ArrayList<number> = _WrlGeometryNodeImporter.numbersOf(texCoordRef!, "point");
        let coordIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "coordIndex");
        let normalIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "normalIndex");
        let colorIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "colorIndex");
        let texCoordIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "texCoordIndex");
        let normalPerVertex: boolean = nodeRef.getValue("normalPerVertex").getBoolean();
        let colorPerVertex: boolean = nodeRef.getValue("colorPerVertex").getBoolean();
        let ccw: boolean = nodeRef.getValue("ccw").getBoolean();
        let pointCount: number = Math.trunc(points.size() / 3);
        let hasNormals: boolean = normalRef !== null && normalValues.size() >= 3;
        let hasColors: boolean = colorRef !== null && colorValues.size() >= 3;
        let hasUvs: boolean = texCoordRef !== null && uvValues.size() >= 2;

        //- Vertices: the points first, then the splits. Each one has its point and the indexes of its normal,
        //- color and texture coordinates (-1: none)
        let vertexPoints: ArrayList<number> = new ArrayList<number>();
        let vertexNormals: ArrayList<number> = new ArrayList<number>();
        let vertexColors: ArrayList<number> = new ArrayList<number>();
        let vertexUvs: ArrayList<number> = new ArrayList<number>();
        let assigned: ArrayList<boolean> = new ArrayList<boolean>();
        let splits: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        for (let i: number = 0; i < pointCount; i++) {
            vertexPoints.add(i);
            vertexNormals.add(-1);
            vertexColors.add(-1);
            vertexUvs.add(-1);
            assigned.add(false);
            splits.add(new ArrayList<number>());
        }

        //- Faces ---------------------------------------------------------------
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let dropped: number = 0;
        let attributeOutOfRange: boolean[] = [false];
        let face: number = 0;
        let start: number = 0;
        for (let i: number = 0; i <= coordIndex.size(); i++) {
            if (i < coordIndex.size() && coordIndex.get(i) >= 0) {
                continue;
            }
            let size: number = i - start;
            if (size === 0 && i === coordIndex.size()) {
                break;
            }
            let valid: boolean = size >= 3;
            for (let k: number = start; valid && k < i; k++) {
                valid = coordIndex.get(k) < pointCount;
            }
            if (!valid) {
                dropped++;
            } else {
                let ids: ArrayList<number> = new ArrayList<number>();
                for (let k: number = start; k < i; k++) {
                    let point: number = coordIndex.get(k);
                    let n: number = hasNormals
                        ? _WrlGeometryNodeImporter.attributeIndex(
                              normalPerVertex,
                              normalIndex,
                              k,
                              point,
                              face,
                              Math.trunc(normalValues.size() / 3),
                              attributeOutOfRange,
                          )
                        : -1;
                    let c: number = hasColors
                        ? _WrlGeometryNodeImporter.attributeIndex(
                              colorPerVertex,
                              colorIndex,
                              k,
                              point,
                              face,
                              Math.trunc(colorValues.size() / 3),
                              attributeOutOfRange,
                          )
                        : -1;
                    let t: number = hasUvs
                        ? _WrlGeometryNodeImporter.attributeIndex(
                              true,
                              texCoordIndex,
                              k,
                              point,
                              face,
                              Math.trunc(uvValues.size() / 2),
                              attributeOutOfRange,
                          )
                        : -1;
                    let id: number = -1;
                    if (!assigned.get(point)) {
                        vertexNormals.set(point, n);
                        vertexColors.set(point, c);
                        vertexUvs.set(point, t);
                        assigned.set(point, true);
                        id = point;
                    }
                    for (let s: number = -1; id < 0 && s < splits.get(point).size(); s++) {
                        let candidate: number = s < 0 ? point : splits.get(point).get(s);
                        if (
                            vertexNormals.get(candidate) === n &&
                            vertexColors.get(candidate) === c &&
                            vertexUvs.get(candidate) === t
                        ) {
                            id = candidate;
                        }
                    }
                    if (id < 0) {
                        id = Math.trunc(vertexPoints.size());
                        vertexPoints.add(point);
                        vertexNormals.add(n);
                        vertexColors.add(c);
                        vertexUvs.add(t);
                        splits.get(point).add(id);
                    }
                    ids.add(id);
                }
                if (!ccw) {
                    let reversed: ArrayList<number> = new ArrayList<number>();
                    for (let k: number = Math.trunc(ids.size()) - 1; k >= 0; k--) {
                        reversed.add(ids.get(k));
                    }
                    ids = reversed;
                }
                faces.add(ids);
            }
            face++;
            start = i + 1;
        }
        if (dropped > 0) {
            lossesRef.add(
                String(Math.trunc(dropped)) + " faces with fewer than 3 vertices or indexes out of range are dropped",
            );
        }
        if (attributeOutOfRange[0]) {
            lossesRef.add(String("normal, color or texture coordinate indexes out of range are ignored"));
        }
        if (nodeRef.getValue("creaseAngle").getNumber(0) > 0 && !hasNormals) {
            lossesRef.add(String("creaseAngle is not applied: the faces are shaded flat"));
        }
        if (faces.size() === 0) {
            lossesRef.add(String("IndexedFaceSet without valid faces is not imported"));
            return null;
        }

        //- Attributes of the vertices -------------------------------------------
        let positions: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let normals: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        let uvs: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        for (let v: number = 0; v < vertexPoints.size(); v++) {
            let p: number = vertexPoints.get(v);
            positions.add(new Vector3Dd(points.get(3 * p), points.get(3 * p + 1), points.get(3 * p + 2)));
            if (hasNormals) {
                let n: number = vertexNormals.get(v);
                normals.add(
                    n < 0
                        ? new Vector3Dd(0, 0, 0)
                        : new Vector3Dd(
                              normalValues.get(3 * n),
                              normalValues.get(3 * n + 1),
                              normalValues.get(3 * n + 2),
                          ),
                );
            }
            if (hasColors) {
                let c: number = vertexColors.get(v);
                colors.add(
                    c < 0
                        ? new ColorRgb()
                        : new ColorRgb(colorValues.get(3 * c), colorValues.get(3 * c + 1), colorValues.get(3 * c + 2)),
                );
            }
            if (hasUvs) {
                let t: number = vertexUvs.get(v);
                uvs.add(t < 0 ? new Vector2Dd() : new Vector2Dd(uvValues.get(2 * t), uvValues.get(2 * t + 1)));
            }
        }

        let triangles: boolean = true;
        let quads: boolean = true;
        for (let f: number = 0; f < faces.size(); f++) {
            triangles = triangles && faces.get(f).size() === 3;
            quads = quads && faces.get(f).size() === 4;
        }
        let vertexCount: number = Math.trunc(positions.size());
        let faceCount: number = Math.trunc(faces.size());

        if (triangles) {
            /// OWN: returned to the caller
            let mesh: TriangleMesh = new TriangleMesh();
            mesh.initVertexPositionsArray(vertexCount);
            for (let v: number = 0; v < vertexCount; v++) {
                mesh.getVertexPositions()![3 * v] = positions.get(v).x();
                mesh.getVertexPositions()![3 * v + 1] = positions.get(v).y();
                mesh.getVertexPositions()![3 * v + 2] = positions.get(v).z();
            }
            mesh.initTriangleArrays(faceCount);
            for (let f: number = 0; f < faceCount; f++) {
                for (let k: number = 0; k < 3; k++) {
                    mesh.getTriangleIndexes()![3 * f + k] = faces.get(f).get(k);
                }
            }
            // Face normals; the vertex normals are the file's, or none (flat)
            mesh.calculateNormals();
            if (!hasNormals) {
                mesh.detachNormals();
            }
            for (let v: number = 0; hasNormals && v < vertexCount; v++) {
                mesh.getVertexNormals()![3 * v] = normals.get(v).x();
                mesh.getVertexNormals()![3 * v + 1] = normals.get(v).y();
                mesh.getVertexNormals()![3 * v + 2] = normals.get(v).z();
            }
            if (hasColors) {
                mesh.initVertexColorsArray();
                for (let v: number = 0; v < vertexCount; v++) {
                    mesh.getVertexColors()![3 * v] = colors.get(v).r();
                    mesh.getVertexColors()![3 * v + 1] = colors.get(v).g();
                    mesh.getVertexColors()![3 * v + 2] = colors.get(v).b();
                }
            }
            if (hasUvs) {
                mesh.initVertexUvsArray();
                for (let v: number = 0; v < vertexCount; v++) {
                    mesh.getVertexUvs()![2 * v] = uvs.get(v).x();
                    mesh.getVertexUvs()![2 * v + 1] = uvs.get(v).y();
                }
            }
            return mesh;
        }

        if (quads) {
            /// OWN: returned to the caller
            let mesh: QuadMesh = new QuadMesh();
            mesh.initVertexPositionsArray(vertexCount);
            for (let v: number = 0; v < vertexCount; v++) {
                mesh.getVertexPositions()![3 * v] = positions.get(v).x();
                mesh.getVertexPositions()![3 * v + 1] = positions.get(v).y();
                mesh.getVertexPositions()![3 * v + 2] = positions.get(v).z();
            }
            mesh.initQuadArrays(faceCount);
            for (let f: number = 0; f < faceCount; f++) {
                let q: ArrayList<number> = faces.get(f);
                mesh.setQuadAt(f, q.get(0), q.get(1), q.get(2), q.get(3));
            }
            if (hasNormals) {
                mesh.initVertexNormalsArray();
                for (let v: number = 0; v < vertexCount; v++) {
                    mesh.getVertexNormals()![3 * v] = normals.get(v).x();
                    mesh.getVertexNormals()![3 * v + 1] = normals.get(v).y();
                    mesh.getVertexNormals()![3 * v + 2] = normals.get(v).z();
                }
            }
            if (hasColors) {
                mesh.initVertexColorsArray();
                for (let v: number = 0; v < vertexCount; v++) {
                    mesh.getVertexColors()![3 * v] = colors.get(v).r();
                    mesh.getVertexColors()![3 * v + 1] = colors.get(v).g();
                    mesh.getVertexColors()![3 * v + 2] = colors.get(v).b();
                }
            }
            if (hasUvs) {
                mesh.initVertexUvsArray();
                for (let v: number = 0; v < vertexCount; v++) {
                    mesh.getVertexUvs()![2 * v] = uvs.get(v).x();
                    mesh.getVertexUvs()![2 * v + 1] = uvs.get(v).y();
                }
            }
            return mesh;
        }

        return new PolygonMesh(
            positions,
            faces,
            normals,
            colors,
            uvs,
            nodeRef.getValue("convex").getBoolean(),
            nodeRef.getValue("solid").getBoolean(),
            nodeRef.getValue("creaseAngle").getNumber(0),
        );
    }

    /**
    @return the surface, owned by the caller, or nullptr when the sizes of
    its fields do not match the grid
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static importElevationGrid(nodeRef: WrlNode, lossesRef: ArrayList<string>): Geometry | null {
        /// BORROW: result of `_WrlGeometryNodeImporter.nodeOf`; valid in this function
        let texCoordRef: WrlNode | null = _WrlGeometryNodeImporter.nodeOf(nodeRef, "texCoord");
        let normals: ArrayList<Vector3Dd> = _WrlGeometryNodeImporter.vectors3Of(
            _WrlGeometryNodeImporter.nodeOf(nodeRef, "normal")!,
            "vector",
        );
        /// OWN: returned to the caller
        let surface: ElevationGridSurface = new ElevationGridSurface(
            Math.trunc(nodeRef.getValue("xDimension").getNumber(0)),
            Math.trunc(nodeRef.getValue("zDimension").getNumber(0)),
            nodeRef.getValue("xSpacing").getNumber(0),
            nodeRef.getValue("zSpacing").getNumber(0),
            _WrlGeometryNodeImporter.numbersOf(nodeRef, "height"),
            normals,
            nodeRef.getValue("normalPerVertex").getBoolean(),
            _WrlGeometryNodeImporter.colorsOf(_WrlGeometryNodeImporter.nodeOf(nodeRef, "color")!),
            nodeRef.getValue("colorPerVertex").getBoolean(),
            texCoordRef === null
                ? new ArrayList<Vector2Dd>()
                : _WrlGeometryNodeImporter.vectors2Of(texCoordRef, "point"),
            nodeRef.getValue("ccw").getBoolean(),
            nodeRef.getValue("solid").getBoolean(),
            nodeRef.getValue("creaseAngle").getNumber(0),
        );
        if (!surface.isValid()) {
            lossesRef.add(
                String(
                    "ElevationGrid whose height, color, normal or texCoord sizes do not match " +
                        "the grid is not imported",
                ),
            );
            return null;
        }
        if (surface.getCreaseAngle() > 0 && normals.size() === 0) {
            lossesRef.add(String("creaseAngle is not applied: the faces are shaded flat"));
        }
        return surface;
    }

    /** @return the surface, owned by the caller */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static importExtrusion(nodeRef: WrlNode, lossesRef: ArrayList<string>): Geometry {
        let axes: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let angles: ArrayList<number> = new ArrayList<number>();
        let orientation: WrlFieldValue = nodeRef.getValue("orientation");
        for (let i: number = 0; i + 3 < orientation.getNumberCount(); i += 4) {
            axes.add(
                new Vector3Dd(orientation.getNumber(i), orientation.getNumber(i + 1), orientation.getNumber(i + 2)),
            );
            angles.add(orientation.getNumber(i + 3));
        }
        let creaseAngle: number = nodeRef.getValue("creaseAngle").getNumber(0);
        if (creaseAngle > 0) {
            lossesRef.add(String("creaseAngle is not applied: the faces are shaded flat"));
        }
        return new ExtrusionSurface(
            _WrlGeometryNodeImporter.vectors2Of(nodeRef, "crossSection"),
            _WrlGeometryNodeImporter.vectors3Of(nodeRef, "spine"),
            _WrlGeometryNodeImporter.vectors2Of(nodeRef, "scale"),
            axes,
            angles,
            nodeRef.getValue("beginCap").getBoolean(),
            nodeRef.getValue("endCap").getBoolean(),
            nodeRef.getValue("ccw").getBoolean(),
            nodeRef.getValue("convex").getBoolean(),
            nodeRef.getValue("solid").getBoolean(),
            creaseAngle,
        );
    }

    /**
    @return the polylines, owned by the caller, or nullptr when the node
    has no valid polyline
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static importLineSet(nodeRef: WrlNode, lossesRef: ArrayList<string>): Geometry | null {
        let points: ArrayList<Vector3Dd> = _WrlGeometryNodeImporter.vectors3Of(
            _WrlGeometryNodeImporter.nodeOf(nodeRef, "coord")!,
            "point",
        );
        let palette: ArrayList<ColorRgb> = _WrlGeometryNodeImporter.colorsOf(
            _WrlGeometryNodeImporter.nodeOf(nodeRef, "color")!,
        );
        let coordIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "coordIndex");
        let colorIndex: ArrayList<number> = _WrlGeometryNodeImporter.integersOf(nodeRef, "colorIndex");
        let perVertex: boolean = nodeRef.getValue("colorPerVertex").getBoolean();
        let hasColors: boolean = palette.size() > 0;
        let outOfRange: boolean[] = [false];
        let dropped: number = 0;

        // A point takes the color of its first corner; a corner of another
        // color gets a copy of the point
        let colors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        let colorOf: ArrayList<number> = new ArrayList<number>();
        let copies: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        for (let i: number = 0; i < points.size(); i++) {
            colors.add(new ColorRgb(1, 1, 1));
            colorOf.add(-1);
            copies.add(new ArrayList<number>());
        }
        let polylines: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let lineColors: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        let current: ArrayList<number> = new ArrayList<number>();
        let corners: ArrayList<number> = new ArrayList<number>();
        let lineNumber: number = 0;
        for (let i: number = 0; i <= coordIndex.size(); i++) {
            let index: number = i < coordIndex.size() ? coordIndex.get(i) : -1;
            if (index >= 0) {
                current.add(index);
                corners.add(Math.trunc(i));
                continue;
            }
            if (current.size() === 0) {
                continue;
            }
            let valid: boolean = current.size() >= 2;
            for (let j: number = 0; valid && j < current.size(); j++) {
                valid = current.get(j) < points.size();
            }
            if (!valid) {
                dropped++;
            } else {
                let line: ArrayList<number> = new ArrayList<number>();
                let lineColor: number =
                    hasColors && !perVertex
                        ? _WrlGeometryNodeImporter.attributeIndex(
                              false,
                              colorIndex,
                              0,
                              0,
                              lineNumber,
                              Math.trunc(palette.size()),
                              outOfRange,
                          )
                        : -1;
                for (let j: number = 0; j < current.size(); j++) {
                    let point: number = current.get(j);
                    let color: number =
                        hasColors && perVertex
                            ? _WrlGeometryNodeImporter.attributeIndex(
                                  true,
                                  colorIndex,
                                  corners.get(j),
                                  point,
                                  lineNumber,
                                  Math.trunc(palette.size()),
                                  outOfRange,
                              )
                            : -1;
                    if (color < 0 || colorOf.get(point) < 0 || colorOf.get(point) === color) {
                        if (color >= 0 && colorOf.get(point) < 0) {
                            colorOf.set(point, color);
                            colors.set(point, palette.get(color));
                        }
                        line.add(point);
                        continue;
                    }
                    let copy: number = -1;
                    for (let c: number = 0; c < copies.get(point).size() && copy < 0; c++) {
                        let candidate: number = copies.get(point).get(c);
                        copy = colorOf.get(candidate) === color ? candidate : -1;
                    }
                    if (copy < 0) {
                        copy = Math.trunc(points.size());
                        points.add(points.get(point));
                        colors.add(palette.get(color));
                        colorOf.add(color);
                        copies.add(new ArrayList<number>());
                        copies.get(point).add(copy);
                    }
                    line.add(copy);
                }
                polylines.add(line);
                lineColors.add(lineColor >= 0 ? palette.get(lineColor) : new ColorRgb(1, 1, 1));
            }
            lineNumber++;
            current.clear();
            corners.clear();
        }

        if (dropped > 0) {
            lossesRef.add(
                String("IndexedLineSet polylines with fewer than 2 points or indexes out of range " + "are dropped: ") +
                    String(Math.trunc(dropped)),
            );
        }
        if (outOfRange[0]) {
            lossesRef.add(String("IndexedLineSet colorIndex out of range: those points are white"));
        }
        if (polylines.size() === 0) {
            lossesRef.add(String("IndexedLineSet without valid polylines is not imported"));
            return null;
        }
        return new PolylineSet(
            points,
            polylines,
            hasColors ? (perVertex ? colors : lineColors) : new ArrayList<ColorRgb>(),
            perVertex,
            _WrlGeometryNodeImporter.pickRadius(points),
        );
    }

    /**
    @return the points, owned by the caller, or nullptr when the node has
    no points
    */
    /// BORROW: `nodeRef`, `lossesRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static importPointSet(nodeRef: WrlNode, lossesRef: ArrayList<string>): Geometry | null {
        let points: ArrayList<Vector3Dd> = _WrlGeometryNodeImporter.vectors3Of(
            _WrlGeometryNodeImporter.nodeOf(nodeRef, "coord")!,
            "point",
        );
        let colors: ArrayList<ColorRgb> = _WrlGeometryNodeImporter.colorsOf(
            _WrlGeometryNodeImporter.nodeOf(nodeRef, "color")!,
        );
        if (points.size() === 0) {
            lossesRef.add(String("PointSet without points is not imported"));
            return null;
        }
        if (colors.size() > 0 && colors.size() < points.size()) {
            lossesRef.add(String("PointSet with fewer colors than points: its colors are left out"));
            colors.clear();
        }
        while (colors.size() > points.size()) {
            colors.remove(colors.size() - 1);
        }
        return new PointCloud(points, colors, _WrlGeometryNodeImporter.pickRadius(points));
    }

    private static readonly PICK_RADIUS_FRACTION: number = 1.0 / 200.0;

    /** Pick radius for points with no size (see the class). */
    private static pickRadius(points: ArrayList<Vector3Dd>): number {
        if (points.size() === 0) {
            return _WrlGeometryNodeImporter.PICK_RADIUS_FRACTION;
        }
        let low: Vector3Dd = points.get(0);
        let high: Vector3Dd = points.get(0);
        for (let i: number = 1; i < points.size(); i++) {
            let v: Vector3Dd = points.get(i);
            low = new Vector3Dd(
                JavaMath.min(low.x(), v.x()),
                JavaMath.min(low.y(), v.y()),
                JavaMath.min(low.z(), v.z()),
            );
            high = new Vector3Dd(
                JavaMath.max(high.x(), v.x()),
                JavaMath.max(high.y(), v.y()),
                JavaMath.max(high.z(), v.z()),
            );
        }
        let diagonal: number = high.subtract(low).length();
        return diagonal > 0 && Double.isFinite(diagonal)
            ? _WrlGeometryNodeImporter.PICK_RADIUS_FRACTION * diagonal
            : _WrlGeometryNodeImporter.PICK_RADIUS_FRACTION;
    }

    /// BORROW: `nodeRef`: valid during the call
    /// ARENA (return): node of the document tables; released with its `WrlDocument`; may be null
    private static nodeOf(nodeRef: WrlNode, field: string): WrlNode | null {
        let value: WrlFieldValue = nodeRef.getValue(field);
        return value.getNodeCount() > 0 ? value.getNode(0) : null;
    }

    /**
    Index of the attribute of a corner: from `indexes` when it is not empty,
    else the point (per vertex) or the face (per face) of the corner.
    @return -1 when it is out of [0, `count`)
    */
    /// BORROW: `outOfRangeRef`: valid during the call
    private static attributeIndex(
        perVertex: boolean,
        indexes: ArrayList<number>,
        corner: number,
        point: number,
        face: number,
        count: number,
        outOfRangeRef: boolean[],
    ): number {
        let index: number;
        if (perVertex) {
            index = indexes.size() > 0 ? (corner < indexes.size() ? indexes.get(corner) : -1) : point;
        } else {
            index = indexes.size() > 0 ? (face < indexes.size() ? indexes.get(face) : -1) : face;
        }
        if (index < 0 || index >= count) {
            outOfRangeRef[0] = true;
            return -1;
        }
        return index;
    }

    /// BORROW: `nodeRef`: valid during the call
    private static integersOf(nodeRef: WrlNode, field: string): ArrayList<number> {
        let result: ArrayList<number> = new ArrayList<number>();
        if (nodeRef === null) {
            return result;
        }
        let value: WrlFieldValue = nodeRef.getValue(field);
        for (let i: number = 0; i < value.getNumberCount(); i++) {
            result.add(Math.trunc(value.getNumber(i)));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call
    private static vectors2Of(nodeRef: WrlNode, field: string): ArrayList<Vector2Dd> {
        let result: ArrayList<Vector2Dd> = new ArrayList<Vector2Dd>();
        let value: WrlFieldValue = nodeRef.getValue(field);
        for (let i: number = 0; i + 1 < value.getNumberCount(); i += 2) {
            result.add(new Vector2Dd(value.getNumber(i), value.getNumber(i + 1)));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call
    private static vectors3Of(nodeRef: WrlNode, field: string): ArrayList<Vector3Dd> {
        let result: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        if (nodeRef === null) {
            return result;
        }
        let value: WrlFieldValue = nodeRef.getValue(field);
        for (let i: number = 0; i + 2 < value.getNumberCount(); i += 3) {
            result.add(new Vector3Dd(value.getNumber(i), value.getNumber(i + 1), value.getNumber(i + 2)));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call
    private static colorsOf(nodeRef: WrlNode): ArrayList<ColorRgb> {
        let result: ArrayList<ColorRgb> = new ArrayList<ColorRgb>();
        let values: ArrayList<Vector3Dd> = _WrlGeometryNodeImporter.vectors3Of(nodeRef, "color");
        for (let i: number = 0; i < values.size(); i++) {
            result.add(new ColorRgb(values.get(i).x(), values.get(i).y(), values.get(i).z()));
        }
        return result;
    }

    /// BORROW: `nodeRef`: valid during the call
    private static numbersOf(nodeRef: WrlNode, field: string): ArrayList<number> {
        let result: ArrayList<number> = new ArrayList<number>();
        if (nodeRef === null) {
            return result;
        }
        let value: WrlFieldValue = nodeRef.getValue(field);
        for (let i: number = 0; i < value.getNumberCount(); i++) {
            result.add(value.getNumber(i));
        }
        return result;
    }
}
