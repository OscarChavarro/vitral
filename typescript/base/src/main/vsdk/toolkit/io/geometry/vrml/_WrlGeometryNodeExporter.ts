import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Box } from "../../../environment/geometry/volume/Box.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Cone } from "../../../environment/geometry/volume/Cone.js";
import { ElevationGridSurface } from "../../../environment/geometry/surface/ElevationGridSurface.js";
import { ExtrusionSurface } from "../../../environment/geometry/surface/ExtrusionSurface.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { GeometryTriangulator } from "../../../environment/geometry/geometricProcessing/GeometryTriangulator.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { MonotoneDecompositionTriangulator } from "../../../environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.js";
import { PointCloud } from "../../../environment/geometry/point/PointCloud.js";
import { Polygon2D } from "../../../environment/geometry/surface/polygon/Polygon2D.js";
import { PolygonMesh } from "../../../environment/geometry/surface/PolygonMesh.js";
import type { PolygonTriangulation } from "../../../environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.js";
import { PolygonalSurface } from "../../../environment/geometry/surface/PolygonalSurface.js";
import { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolylineSet } from "../../../environment/geometry/curve/PolylineSet.js";
import { QuadMesh } from "../../../environment/geometry/surface/QuadMesh.js";
import { Sphere } from "../../../environment/geometry/volume/Sphere.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { TriangleMeshGroup } from "../../../environment/geometry/surface/TriangleMeshGroup.js";
import type { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Volume } from "../../../environment/geometry/volume/Volume.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNode } from "./WrlNode.js";
import type { _PolyhedralBoundedSolidFace } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidVertex } from "../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { _WrlNodeBuilder } from "./_WrlNodeBuilder.js";

//= Values ====================================================================
//= Nodes =====================================================================
//= Polygons ==================================================================
//= Geometry ==================================================================

/**
VITRAL geometry as VRML geometry nodes (clause 6), the inverse of
`_WrlGeometryNodeImporter`:

- `Sphere`, `Box`, `Cone` with equal radii (`Cylinder`) or with a zero
top radius (`Cone`), each with the map between the conventions of the
two primitives;
- `TriangleMesh`, `QuadMesh` and `PolygonMesh` as `IndexedFaceSet`;
- `ElevationGridSurface`, `ExtrusionSurface`, `PolylineSet` and
`PointCloud` as `ElevationGrid`, `Extrusion`, `IndexedLineSet` and
`PointSet`;
- any other geometry as an `IndexedFaceSet` of the polygons of its
boundary representation, or of its triangles.

Private to the package: `WrlSceneExporter` uses it. The nodes go to the
list of the document being built.
*/
export class _WrlGeometryNodeExporter {
    private omittingDefaults: boolean;

    /// BORROW: node list of the `WrlSceneExporter` that holds this object; must outlive it
    private nodesRef: ArrayList<WrlNode>;

    private static numbersOf(vectors: ArrayList<Vector3Dd>): ArrayList<number> {
        let numbers: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < vectors.size(); i++) {
            numbers.add(vectors.get(i).x());
            numbers.add(vectors.get(i).y());
            numbers.add(vectors.get(i).z());
        }
        return numbers;
    }

    // C++ port note: overloads of numbersOf there, which have the same
    // erasure here
    private static numbersOf2D(vectors: ArrayList<Vector2Dd>): ArrayList<number> {
        let numbers: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < vectors.size(); i++) {
            numbers.add(vectors.get(i).x());
            numbers.add(vectors.get(i).y());
        }
        return numbers;
    }

    private static numbersOfColors(colors: ArrayList<ColorRgb>): ArrayList<number> {
        let numbers: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < colors.size(); i++) {
            numbers.add(colors.get(i).r());
            numbers.add(colors.get(i).g());
            numbers.add(colors.get(i).b());
        }
        return numbers;
    }

    /**
    The values of a mesh array; none for a null one.
    C++ port note: the C++ meshes keep lists
    */
    private static listOf(values: Float64Array | null): ArrayList<number> {
        let list: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; values !== null && i < values.length; i++) {
            list.add(values[i]!);
        }
        return list;
    }

    /**
    Index lists one after the other, each one ended by -1
    */
    private static indexesOf(lists: ArrayList<ArrayList<number>>): ArrayList<number> {
        let numbers: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < lists.size(); i++) {
            for (let j: number = 0; j < lists.get(i).size(); j++) {
                numbers.add(lists.get(i).get(j));
            }
            numbers.add(-1.0);
        }
        return numbers;
    }

    private static mapped(points: ArrayList<Vector3Dd>, map: Matrix4x4d): ArrayList<Vector3Dd> {
        let result: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        for (let i: number = 0; i < points.size(); i++) {
            result.add(map.multiply(points.get(i)));
        }
        return result;
    }

    /**
    The polygons of a geometry, counterclockwise seen from outside: those of
    a mesh, else of its boundary representation, else its triangles.
    @param closedRef true for the boundary of a volume
    @return false when it has none
    */
    /// BORROW: `geometryRef`, `pointsRef`, `facesRef`, `closedRef`: valid during the call
    private static polygonsOf(
        geometryRef: Geometry,
        pointsRef: ArrayList<Vector3Dd>,
        facesRef: ArrayList<ArrayList<number>>,
        closedRef: boolean[],
    ): boolean {
        /// BORROW: parameter `geometryRef`; valid in this function
        let trianglesRef: TriangleMesh | null =
            geometryRef instanceof TriangleMesh ? (geometryRef as TriangleMesh) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let quadsRef: QuadMesh | null = geometryRef instanceof QuadMesh ? (geometryRef as QuadMesh) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let polygonsRef: PolygonMesh | null = geometryRef instanceof PolygonMesh ? (geometryRef as PolygonMesh) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let surfaceRef: PolygonalSurface | null =
            geometryRef instanceof PolygonalSurface ? (geometryRef as PolygonalSurface) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let volumeRef: Volume | null = geometryRef instanceof Volume ? (geometryRef as Volume) : null;
        closedRef[0] = volumeRef !== null;
        if (trianglesRef !== null || quadsRef !== null) {
            let positions: Float64Array | null =
                trianglesRef !== null ? trianglesRef.getVertexPositions() : quadsRef!.getVertexPositions();
            let corners: number = trianglesRef !== null ? 3 : 4;
            let indexes: Int32Array | null =
                trianglesRef !== null ? trianglesRef.getTriangleIndexes() : quadsRef!.getQuadIndices();
            for (let i: number = 0; positions !== null && i + 2 < positions.length; i += 3) {
                pointsRef.add(new Vector3Dd(positions[i]!, positions[i + 1]!, positions[i + 2]!));
            }
            for (let i: number = 0; indexes !== null && i + corners <= indexes.length; i += corners) {
                let face: ArrayList<number> = new ArrayList<number>();
                for (let k: number = 0; k < corners; k++) {
                    face.add(indexes[i + k]!);
                }
                facesRef.add(face);
            }
        } else if (polygonsRef !== null) {
            for (let v: number = 0; v < polygonsRef.getVertexCount(); v++) {
                pointsRef.add(polygonsRef.getPosition(v));
            }
            for (let f: number = 0; f < polygonsRef.getFaceCount(); f++) {
                facesRef.add(polygonsRef.getFace(f));
            }
        } else if (volumeRef instanceof PolyhedralBoundedSolid) {
            _WrlGeometryNodeExporter.addBrepPolygons(volumeRef, pointsRef, facesRef);
        } else if (surfaceRef !== null || volumeRef !== null) {
            /// OWN: released at the end of this function; may be null
            let solid: PolyhedralBoundedSolid | null =
                surfaceRef !== null
                    ? surfaceRef.exportToPolyhedralBoundedSolid()
                    : volumeRef!.exportToPolyhedralBoundedSolid();
            if (solid !== null) {
                _WrlGeometryNodeExporter.addBrepPolygons(solid, pointsRef, facesRef);
            }
        } else {
            let group: TriangleMeshGroup | null = GeometryTriangulator.exportToTriangleMeshGroup(geometryRef);
            if (group !== null) {
                for (let m: number = 0; m < group.getMeshes().length; m++) {
                    let meshFaces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
                    let meshPoints: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
                    let meshClosed: boolean[] = [false];
                    _WrlGeometryNodeExporter.polygonsOf(group.getMeshes()[m]!, meshPoints, meshFaces, meshClosed);
                    let offset: number = Math.trunc(pointsRef.size());
                    pointsRef.addAll(meshPoints);
                    for (let f: number = 0; f < meshFaces.size(); f++) {
                        let face: ArrayList<number> = new ArrayList<number>();
                        for (let k: number = 0; k < meshFaces.get(f).size(); k++) {
                            face.add(offset + meshFaces.get(f).get(k));
                        }
                        facesRef.add(face);
                    }
                }
            }
        }
        return facesRef.size() > 0;
    }

    /**
    One polygon per face with one loop. A face with holes is triangulated in
    its plane, since an IndexedFaceSet has no holes. Faces without area (the
    wires and points of curves) are left out.
    */
    /// BORROW: `solidRef`, `pointsRef`, `facesRef`: valid during the call
    private static addBrepPolygons(
        solidRef: PolyhedralBoundedSolid,
        pointsRef: ArrayList<Vector3Dd>,
        facesRef: ArrayList<ArrayList<number>>,
    ): void {
        let indexes: Map<_PolyhedralBoundedSolidVertex, number> = new Map<_PolyhedralBoundedSolidVertex, number>();
        for (let i: number = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            let faceRef: _PolyhedralBoundedSolidFace | null = solidRef.getPolygonsList().get(i);
            if (faceRef!.getBoundariesList().size() === 0 || faceRef!.getContainingPlane() === null) {
                continue;
            }
            if (faceRef!.getBoundariesList().size() > 1) {
                _WrlGeometryNodeExporter.addTriangulatedFace(faceRef!, pointsRef, facesRef, indexes);
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            let startRef: _PolyhedralBoundedSolidHalfEdge | null = faceRef!
                .getBoundariesList()
                .get(0)!
                .getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let currentRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
            let polygon: ArrayList<number> = new ArrayList<number>();
            do {
                if (currentRef === null || currentRef.getStartingVertex() === null) {
                    polygon.clear();
                    break;
                }
                polygon.add(_WrlGeometryNodeExporter.indexOf(currentRef.getStartingVertex(), pointsRef, indexes));
                currentRef = currentRef.next();
            } while (currentRef !== startRef);
            if (polygon.size() >= 3) {
                facesRef.add(polygon);
            }
        }
    }

    /// BORROW: `faceRef`, `pointsRef`, `facesRef`, `indexesRef`: valid during the call
    private static addTriangulatedFace(
        faceRef: _PolyhedralBoundedSolidFace,
        pointsRef: ArrayList<Vector3Dd>,
        facesRef: ArrayList<ArrayList<number>>,
        indexesRef: Map<_PolyhedralBoundedSolidVertex, number>,
    ): void {
        // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
        let n: Vector3Dd = faceRef.getContainingPlane()!.getNormal().normalized();
        let reference: Vector3Dd =
            JavaMath.abs(n.x()) <= JavaMath.abs(n.y()) && JavaMath.abs(n.x()) <= JavaMath.abs(n.z())
                ? new Vector3Dd(1, 0, 0)
                : JavaMath.abs(n.y()) <= JavaMath.abs(n.z())
                  ? new Vector3Dd(0, 1, 0)
                  : new Vector3Dd(0, 0, 1);
        let u: Vector3Dd = reference.crossProduct(n).normalized();
        let v: Vector3Dd = n.crossProduct(u);
        let origin: Vector3Dd = faceRef
            .getBoundariesList()
            .get(0)!
            .getBoundaryStartHalfEdge()!
            .getStartingVertex()
            .getPosition();

        let polygon: Polygon2D = new Polygon2D();
        let ids: ArrayList<number> = new ArrayList<number>();
        for (let l: number = 0; l < faceRef.getBoundariesList().size(); l++) {
            if (l > 0) {
                polygon.nextLoop();
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            let startRef: _PolyhedralBoundedSolidHalfEdge | null = faceRef
                .getBoundariesList()
                .get(l)!
                .getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let currentRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
            do {
                if (currentRef === null || currentRef.getStartingVertex() === null) {
                    return;
                }
                let d: Vector3Dd = currentRef.getStartingVertex().getPosition().subtract(origin);
                polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
                ids.add(_WrlGeometryNodeExporter.indexOf(currentRef.getStartingVertex(), pointsRef, indexesRef));
                currentRef = currentRef.next();
            } while (currentRef !== startRef);
        }
        let triangulator: MonotoneDecompositionTriangulator = new MonotoneDecompositionTriangulator();
        let triangulation: PolygonTriangulation = triangulator.triangulate(polygon);
        for (let k: number = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++) {
            let added: Vector2Dd = triangulation.getVertex(k);
            ids.add(Math.trunc(pointsRef.size()));
            pointsRef.add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
        }
        for (let t: number = 0; t < triangulation.getTriangleCount(); t++) {
            let triangle: ArrayList<number> = new ArrayList<number>();
            for (let corner: number = 0; corner < 3; corner++) {
                triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
            }
            facesRef.add(triangle);
        }
    }

    /// ARENA: `vertexRef`: vertex of the `verticesList` of the solid; also a key of the indexes during the export
    /// BORROW: `pointsRef`, `indexesRef`: valid during the call
    private static indexOf(
        vertexRef: _PolyhedralBoundedSolidVertex,
        pointsRef: ArrayList<Vector3Dd>,
        indexesRef: Map<_PolyhedralBoundedSolidVertex, number>,
    ): number {
        let known: number | null = indexesRef.get(vertexRef) ?? null;
        if (known !== null) {
            return known;
        }
        let index: number = Math.trunc(pointsRef.size());
        pointsRef.add(vertexRef.getPosition());
        indexesRef.set(vertexRef, index);
        return index;
    }

    /**
    A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    */
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be null
    private valuesNode(type: string, field: string, values: ArrayList<number>): WrlNode | null {
        if (values.size() === 0) {
            return null;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder(type, this.omittingDefaults);
        builder.addNumbers(field, values);
        return builder.build(this.nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document
    private faceSetNode(
        points: ArrayList<number>,
        faces: ArrayList<ArrayList<number>>,
        normals: ArrayList<number>,
        colors: ArrayList<number>,
        uvs: ArrayList<number>,
        convex: boolean,
        solid: boolean,
        creaseAngle: number,
    ): WrlNode {
        // Normals, colors and texture coordinates per vertex, indexed as the points (6.23)
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("IndexedFaceSet", this.omittingDefaults);
        builder.addNode("coord", this.valuesNode("Coordinate", "point", points)!);
        builder.addNumbers("coordIndex", _WrlGeometryNodeExporter.indexesOf(faces));
        builder.addNode("normal", this.valuesNode("Normal", "vector", normals)!);
        builder.addNode("color", this.valuesNode("Color", "color", colors)!);
        builder.addNode("texCoord", this.valuesNode("TextureCoordinate", "point", uvs)!);
        builder.addBoolean("convex", convex);
        builder.addBoolean("solid", solid);
        builder.addNumber("creaseAngle", creaseAngle);
        return builder.build(this.nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document
    private lineSetNode(
        points: ArrayList<Vector3Dd>,
        polylines: ArrayList<ArrayList<number>>,
        colors: ArrayList<ColorRgb>,
        colorPerVertex: boolean,
    ): WrlNode {
        // Colors per point, or per polyline, without colorIndex (6.24)
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("IndexedLineSet", this.omittingDefaults);
        builder.addNode("coord", this.valuesNode("Coordinate", "point", _WrlGeometryNodeExporter.numbersOf(points))!);
        builder.addNumbers("coordIndex", _WrlGeometryNodeExporter.indexesOf(polylines));
        builder.addNode("color", this.valuesNode("Color", "color", _WrlGeometryNodeExporter.numbersOfColors(colors))!);
        builder.addBoolean("colorPerVertex", colorPerVertex);
        return builder.build(this.nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document
    private pointSetNode(points: ArrayList<Vector3Dd>, colors: ArrayList<ColorRgb>): WrlNode {
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("PointSet", this.omittingDefaults);
        builder.addNode("coord", this.valuesNode("Coordinate", "point", _WrlGeometryNodeExporter.numbersOf(points))!);
        builder.addNode("color", this.valuesNode("Color", "color", _WrlGeometryNodeExporter.numbersOfColors(colors))!);
        return builder.build(this.nodesRef);
    }

    /**
    The polygons of the geometry through the map, without attributes; a reflection reverses them
    */
    /// BORROW: `geometryRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be null
    private polygonsNode(geometryRef: Geometry, map: Matrix4x4d): WrlNode | null {
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let closed: boolean[] = [false];
        if (!_WrlGeometryNodeExporter.polygonsOf(geometryRef, points, faces, closed)) {
            return null;
        }
        let reversed: boolean = map.determinant() < 0.0;
        let triangles: boolean = true;
        for (let f: number = 0; f < faces.size(); f++) {
            triangles = triangles && faces.get(f).size() === 3;
            if (reversed) {
                let face: ArrayList<number> = new ArrayList<number>();
                for (let k: number = faces.get(f).size() - 1; k >= 0; k--) {
                    face.add(faces.get(f).get(k));
                }
                faces.set(f, face);
            }
        }
        return this.faceSetNode(
            _WrlGeometryNodeExporter.numbersOf(_WrlGeometryNodeExporter.mapped(points, map)),
            faces,
            new ArrayList<number>(),
            new ArrayList<number>(),
            new ArrayList<number>(),
            triangles,
            closed[0]!,
            0.0,
        );
    }

    /**
    TriangleMesh, QuadMesh or PolygonMesh; nullptr for any other geometry
    */
    /// BORROW: `geometryRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be null
    private meshNode(geometryRef: Geometry): WrlNode | null {
        let points: ArrayList<number> = new ArrayList<number>();
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let normals: ArrayList<number> = new ArrayList<number>();
        let colors: ArrayList<number> = new ArrayList<number>();
        let uvs: ArrayList<number> = new ArrayList<number>();
        let convex: boolean = true;
        let solid: boolean = true;
        let creaseAngle: number = 0.0;
        /// BORROW: parameter `geometryRef`; valid in this function
        let trianglesRef: TriangleMesh | null =
            geometryRef instanceof TriangleMesh ? (geometryRef as TriangleMesh) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let quadsRef: QuadMesh | null = geometryRef instanceof QuadMesh ? (geometryRef as QuadMesh) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let polygonsRef: PolygonMesh | null = geometryRef instanceof PolygonMesh ? (geometryRef as PolygonMesh) : null;
        if (trianglesRef !== null || quadsRef !== null) {
            let vertexCount: number =
                trianglesRef !== null ? trianglesRef.getNumVertices() : quadsRef!.getNumVertices();
            let corners: number = trianglesRef !== null ? 3 : 4;
            let indexes: Int32Array | null =
                trianglesRef !== null ? trianglesRef.getTriangleIndexes() : quadsRef!.getQuadIndices();
            points = _WrlGeometryNodeExporter.listOf(
                trianglesRef !== null ? trianglesRef.getVertexPositions() : quadsRef!.getVertexPositions(),
            );
            for (let i: number = 0; indexes !== null && i + corners <= indexes.length; i += corners) {
                let face: ArrayList<number> = new ArrayList<number>();
                for (let k: number = 0; k < corners; k++) {
                    face.add(indexes[i + k]!);
                }
                faces.add(face);
            }
            let vertexNormals: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                trianglesRef !== null ? trianglesRef.getVertexNormals() : quadsRef!.getVertexNormals(),
            );
            let vertexColors: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                trianglesRef !== null ? trianglesRef.getVertexColors() : quadsRef!.getVertexColors(),
            );
            let vertexUvs: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                trianglesRef !== null ? trianglesRef.getVertexUvs() : quadsRef!.getVertexUvs(),
            );
            if (vertexNormals.size() === 3 * vertexCount) {
                normals = vertexNormals;
            }
            if (vertexColors.size() === 3 * vertexCount) {
                colors = vertexColors;
            }
            if (vertexUvs.size() === 2 * vertexCount) {
                uvs = vertexUvs;
            }
        } else if (polygonsRef !== null) {
            for (let v: number = 0; v < polygonsRef.getVertexCount(); v++) {
                let p: Vector3Dd = polygonsRef.getPosition(v);
                points.add(p.x());
                points.add(p.y());
                points.add(p.z());
                if (polygonsRef.hasNormals()) {
                    let n: Vector3Dd = polygonsRef.getNormal(v);
                    normals.add(n.x());
                    normals.add(n.y());
                    normals.add(n.z());
                }
                if (polygonsRef.hasColors()) {
                    let c: ColorRgb = polygonsRef.getColor(v);
                    colors.add(c.r());
                    colors.add(c.g());
                    colors.add(c.b());
                }
                if (polygonsRef.hasUvs()) {
                    let t: Vector2Dd = polygonsRef.getUv(v);
                    uvs.add(t.x());
                    uvs.add(t.y());
                }
            }
            for (let f: number = 0; f < polygonsRef.getFaceCount(); f++) {
                faces.add(polygonsRef.getFace(f));
            }
            convex = polygonsRef.isConvex();
            solid = polygonsRef.isSolid();
            creaseAngle = polygonsRef.getCreaseAngle();
        } else {
            return null;
        }
        return this.faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
    }

    /// BORROW: `geometryRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document
    private elevationGridNode(geometryRef: Geometry): WrlNode {
        /// BORROW: parameter `geometryRef`; valid in this function
        let gridRef: ElevationGridSurface | null =
            geometryRef instanceof ElevationGridSurface ? (geometryRef as ElevationGridSurface) : null;
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("ElevationGrid", this.omittingDefaults);
        builder.addNode(
            "color",
            this.valuesNode("Color", "color", _WrlGeometryNodeExporter.numbersOfColors(gridRef!.getColors()))!,
        );
        builder.addNode(
            "normal",
            this.valuesNode("Normal", "vector", _WrlGeometryNodeExporter.numbersOf(gridRef!.getNormals()))!,
        );
        builder.addNode(
            "texCoord",
            this.valuesNode(
                "TextureCoordinate",
                "point",
                _WrlGeometryNodeExporter.numbersOf2D(gridRef!.getTextureCoordinates()),
            )!,
        );
        builder.addNumbers("height", gridRef!.getHeights());
        builder.addBoolean("ccw", gridRef!.isCcw());
        builder.addBoolean("colorPerVertex", gridRef!.isColorPerVertex());
        builder.addNumber("creaseAngle", gridRef!.getCreaseAngle());
        builder.addBoolean("normalPerVertex", gridRef!.isNormalPerVertex());
        builder.addBoolean("solid", gridRef!.isSolid());
        builder.addValue("xDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, gridRef!.getXDimension()));
        builder.addNumber("xSpacing", gridRef!.getXSpacing());
        builder.addValue("zDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, gridRef!.getZDimension()));
        builder.addNumber("zSpacing", gridRef!.getZSpacing());
        return builder.build(this.nodesRef);
    }

    /// BORROW: `geometryRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document
    private extrusionNode(geometryRef: Geometry): WrlNode {
        /// BORROW: parameter `geometryRef`; valid in this function
        let extrusionRef: ExtrusionSurface | null =
            geometryRef instanceof ExtrusionSurface ? (geometryRef as ExtrusionSurface) : null;
        let orientation: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < extrusionRef!.getOrientationAxes().size(); i++) {
            let axis: Vector3Dd = extrusionRef!.getOrientationAxes().get(i);
            orientation.add(axis.x());
            orientation.add(axis.y());
            orientation.add(axis.z());
            orientation.add(extrusionRef!.getOrientationAngles().get(i));
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Extrusion", this.omittingDefaults);
        builder.addBoolean("beginCap", extrusionRef!.hasBeginCap());
        builder.addBoolean("ccw", extrusionRef!.isCcw());
        builder.addBoolean("convex", extrusionRef!.isConvex());
        builder.addNumber("creaseAngle", extrusionRef!.getCreaseAngle());
        builder.addNumbers("crossSection", _WrlGeometryNodeExporter.numbersOf2D(extrusionRef!.getCrossSection()));
        builder.addBoolean("endCap", extrusionRef!.hasEndCap());
        builder.addNumbers("orientation", orientation);
        builder.addNumbers("scale", _WrlGeometryNodeExporter.numbersOf2D(extrusionRef!.getScales()));
        builder.addBoolean("solid", extrusionRef!.isSolid());
        builder.addNumbers("spine", _WrlGeometryNodeExporter.numbersOf(extrusionRef!.getSpine()));
        return builder.build(this.nodesRef);
    }

    /// BORROW: `inNodesRef`: node list of the `WrlSceneExporter` that holds this object; must outlive it
    public constructor(inOmittingDefaults: boolean, inNodesRef: ArrayList<WrlNode>) {
        this.omittingDefaults = inOmittingDefaults;
        this.nodesRef = inNodesRef;
    }

    /**
    The node of a geometry.
    @param localRef takes the VITRAL geometry to the VRML node: the shape is
    placed by the body placement times its inverse
    @param lossesRef what the node cannot keep
    @return nullptr when the geometry has no node and no polygons
    */
    /// BORROW: `geometryRef`, `localRef`, `lossesRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be null
    public exportGeometry(geometryRef: Geometry, localRef: Matrix4x4d[], lossesRef: ArrayList<string>): WrlNode | null {
        localRef[0] = new Matrix4x4d();
        /// BORROW: parameter `geometryRef`; valid in this function
        let sphereRef: Sphere | null = geometryRef instanceof Sphere ? (geometryRef as Sphere) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let boxRef: Box | null = geometryRef instanceof Box ? (geometryRef as Box) : null;
        /// BORROW: parameter `geometryRef`; valid in this function
        let coneRef: Cone | null = geometryRef instanceof Cone ? (geometryRef as Cone) : null;
        if (sphereRef !== null) {
            // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
            localRef[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Sphere", this.omittingDefaults);
            builder.addNumber("radius", sphereRef.getRadius());
            return builder.build(this.nodesRef);
        }
        if (boxRef !== null) {
            // A VRML Box is centred on the origin
            localRef[0] = new Matrix4x4d().translation(boxRef.getCenter().multiply(-1.0));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Box", this.omittingDefaults);
            builder.addVector("size", boxRef.getSize());
            return builder.build(this.nodesRef);
        }
        let cylinder: boolean =
            coneRef !== null && coneRef.getBottomRadius() > 0.0 && coneRef.getTopRadius() === coneRef.getBottomRadius();
        let pointed: boolean = coneRef !== null && coneRef.getBottomRadius() > 0.0 && coneRef.getTopRadius() === 0.0;
        if (cylinder || pointed) {
            // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
            localRef[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -coneRef!.getHeight() / 2.0));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder(cylinder ? "Cylinder" : "Cone", this.omittingDefaults);
            builder.addNumber(cylinder ? "radius" : "bottomRadius", coneRef!.getBottomRadius());
            builder.addNumber("height", coneRef!.getHeight());
            builder.addBoolean("side", coneRef!.hasSide());
            builder.addBoolean("bottom", coneRef!.hasBottom());
            if (cylinder) {
                builder.addBoolean("top", coneRef!.hasTop());
            }
            return builder.build(this.nodesRef);
        }
        /// BORROW: result of `_WrlGeometryNodeExporter.meshNode`; valid in this function
        let meshRef: WrlNode | null = this.meshNode(geometryRef);
        if (meshRef !== null) {
            return meshRef;
        }
        if ((geometryRef instanceof ElevationGridSurface ? (geometryRef as ElevationGridSurface) : null) !== null) {
            return this.elevationGridNode(geometryRef);
        }
        if ((geometryRef instanceof ExtrusionSurface ? (geometryRef as ExtrusionSurface) : null) !== null) {
            return this.extrusionNode(geometryRef);
        }
        /// BORROW: parameter `geometryRef`; valid in this function
        let linesRef: PolylineSet | null = geometryRef instanceof PolylineSet ? (geometryRef as PolylineSet) : null;
        if (linesRef !== null) {
            return this.lineSetNode(
                linesRef.getPoints(),
                linesRef.getPolylines(),
                linesRef.getColors(),
                linesRef.isColorPerVertex(),
            );
        }
        /// BORROW: parameter `geometryRef`; valid in this function
        let cloudRef: PointCloud | null = geometryRef instanceof PointCloud ? (geometryRef as PointCloud) : null;
        if (cloudRef !== null) {
            return this.pointSetNode(cloudRef.getPoints(), cloudRef.getColors());
        }
        /// BORROW: result of `_WrlGeometryNodeExporter.polygonsNode`; valid in this function
        let polygonsRef: WrlNode | null = this.polygonsNode(geometryRef, new Matrix4x4d());
        lossesRef.add(
            polygonsRef !== null
                ? String(coneRef !== null ? "a truncated Cone" : "a geometry with no VRML node") +
                      " is written as an IndexedFaceSet of its polygons"
                : String("a geometry with no VRML node and no polygons is left out"),
        );
        return polygonsRef;
    }

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    /// BORROW: `geometryRef`: valid during the call
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be null
    public exportPlaced(geometryRef: Geometry, placement: Matrix4x4d): WrlNode | null {
        /// BORROW: parameter `geometryRef`; valid in this function
        let linesRef: PolylineSet | null = geometryRef instanceof PolylineSet ? (geometryRef as PolylineSet) : null;
        if (linesRef !== null) {
            return this.lineSetNode(
                _WrlGeometryNodeExporter.mapped(linesRef.getPoints(), placement),
                linesRef.getPolylines(),
                linesRef.getColors(),
                linesRef.isColorPerVertex(),
            );
        }
        /// BORROW: parameter `geometryRef`; valid in this function
        let cloudRef: PointCloud | null = geometryRef instanceof PointCloud ? (geometryRef as PointCloud) : null;
        if (cloudRef !== null) {
            return this.pointSetNode(
                _WrlGeometryNodeExporter.mapped(cloudRef.getPoints(), placement),
                cloudRef.getColors(),
            );
        }
        return this.polygonsNode(geometryRef, placement);
    }
}
