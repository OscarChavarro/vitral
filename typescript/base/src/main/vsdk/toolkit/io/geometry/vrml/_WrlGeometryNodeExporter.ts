import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Box } from "../../../environment/geometry/volume/Box.js";
import type { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Cone } from "../../../environment/geometry/volume/Cone.js";
import { ElevationGridSurface } from "../../../environment/geometry/surface/ElevationGridSurface.js";
import { ExtrusionSurface } from "../../../environment/geometry/surface/ExtrusionSurface.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { GeometryTriangulator } from "../../../environment/geometry/geometricProcessing/GeometryTriangulator.js";
import { Matrix4x4d } from "../../../common/linealAlgebra/Matrix4x4d.js";
import { MonotoneDecompositionTriangulator } from "../../../environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.js";
import { PointCloud } from "../../../environment/geometry/point/PointCloud.js";
import { Polygon2D } from "../../../environment/geometry/surface/polygon/Polygon2D.js";
import { PolygonMesh } from "../../../environment/geometry/surface/PolygonMesh.js";
import type { PolygonTriangulation } from "../../../environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.js";
import { PolygonalSurface } from "../../../environment/geometry/surface/PolygonalSurface.js";
import type { PolyhedralBoundedSolid } from "../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolylineSet } from "../../../environment/geometry/curve/PolylineSet.js";
import { QuadMesh } from "../../../environment/geometry/surface/QuadMesh.js";
import { Sphere } from "../../../environment/geometry/volume/Sphere.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { TriangleMeshGroup } from "../../../environment/geometry/surface/TriangleMeshGroup.js";
import type { Vector2Dd } from "../../../common/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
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

    private nodes: ArrayList<WrlNode>;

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
    @param closed true for the boundary of a volume
    @return false when it has none
    */
    private static polygonsOf(
        geometry: Geometry,
        points: ArrayList<Vector3Dd>,
        faces: ArrayList<ArrayList<number>>,
        closed: boolean[],
    ): boolean {
        let triangles: TriangleMesh | null = geometry instanceof TriangleMesh ? (geometry as TriangleMesh) : null;
        let quads: QuadMesh | null = geometry instanceof QuadMesh ? (geometry as QuadMesh) : null;
        let polygons: PolygonMesh | null = geometry instanceof PolygonMesh ? (geometry as PolygonMesh) : null;
        let surface: PolygonalSurface | null =
            geometry instanceof PolygonalSurface ? (geometry as PolygonalSurface) : null;
        let volume: Volume | null = geometry instanceof Volume ? (geometry as Volume) : null;
        closed[0] = volume !== null;
        if (triangles !== null || quads !== null) {
            let positions: Float64Array | null =
                triangles !== null ? triangles.getVertexPositions() : quads!.getVertexPositions();
            let corners: number = triangles !== null ? 3 : 4;
            let indexes: Int32Array | null =
                triangles !== null ? triangles.getTriangleIndexes() : quads!.getQuadIndices();
            for (let i: number = 0; positions !== null && i + 2 < positions.length; i += 3) {
                points.add(new Vector3Dd(positions[i]!, positions[i + 1]!, positions[i + 2]!));
            }
            for (let i: number = 0; indexes !== null && i + corners <= indexes.length; i += corners) {
                let face: ArrayList<number> = new ArrayList<number>();
                for (let k: number = 0; k < corners; k++) {
                    face.add(indexes[i + k]!);
                }
                faces.add(face);
            }
        } else if (polygons !== null) {
            for (let v: number = 0; v < polygons.getVertexCount(); v++) {
                points.add(polygons.getPosition(v));
            }
            for (let f: number = 0; f < polygons.getFaceCount(); f++) {
                faces.add(polygons.getFace(f));
            }
        } else if (surface !== null || volume !== null) {
            let solid: PolyhedralBoundedSolid | null =
                surface !== null ? surface.exportToPolyhedralBoundedSolid() : volume!.exportToPolyhedralBoundedSolid();
            if (solid !== null) {
                _WrlGeometryNodeExporter.addBrepPolygons(solid, points, faces);
            }
        } else {
            let group: TriangleMeshGroup | null = GeometryTriangulator.exportToTriangleMeshGroup(geometry);
            if (group !== null) {
                for (let m: number = 0; m < group.getMeshes().length; m++) {
                    let meshFaces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
                    let meshPoints: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
                    let meshClosed: boolean[] = [false];
                    _WrlGeometryNodeExporter.polygonsOf(group.getMeshes()[m]!, meshPoints, meshFaces, meshClosed);
                    let offset: number = Math.trunc(points.size());
                    points.addAll(meshPoints);
                    for (let f: number = 0; f < meshFaces.size(); f++) {
                        let face: ArrayList<number> = new ArrayList<number>();
                        for (let k: number = 0; k < meshFaces.get(f).size(); k++) {
                            face.add(offset + meshFaces.get(f).get(k));
                        }
                        faces.add(face);
                    }
                }
            }
        }
        return faces.size() > 0;
    }

    /**
    One polygon per face with one loop. A face with holes is triangulated in
    its plane, since an IndexedFaceSet has no holes. Faces without area (the
    wires and points of curves) are left out.
    */
    private static addBrepPolygons(
        solid: PolyhedralBoundedSolid,
        points: ArrayList<Vector3Dd>,
        faces: ArrayList<ArrayList<number>>,
    ): void {
        let indexes: Map<_PolyhedralBoundedSolidVertex, number> = new Map<_PolyhedralBoundedSolidVertex, number>();
        for (let i: number = 0; i < solid.getPolygonsList().size(); i++) {
            let face: _PolyhedralBoundedSolidFace | null = solid.getPolygonsList().get(i);
            if (face!.getBoundariesList().size() === 0 || face!.getContainingPlane() === null) {
                continue;
            }
            if (face!.getBoundariesList().size() > 1) {
                _WrlGeometryNodeExporter.addTriangulatedFace(face!, points, faces, indexes);
                continue;
            }
            let start: _PolyhedralBoundedSolidHalfEdge | null = face!
                .getBoundariesList()
                .get(0)!
                .getBoundaryStartHalfEdge();
            let current: _PolyhedralBoundedSolidHalfEdge | null = start;
            let polygon: ArrayList<number> = new ArrayList<number>();
            do {
                if (current === null || current.getStartingVertex() === null) {
                    polygon.clear();
                    break;
                }
                polygon.add(_WrlGeometryNodeExporter.indexOf(current.getStartingVertex(), points, indexes));
                current = current.next();
            } while (current !== start);
            if (polygon.size() >= 3) {
                faces.add(polygon);
            }
        }
    }

    private static addTriangulatedFace(
        face: _PolyhedralBoundedSolidFace,
        points: ArrayList<Vector3Dd>,
        faces: ArrayList<ArrayList<number>>,
        indexes: Map<_PolyhedralBoundedSolidVertex, number>,
    ): void {
        // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
        let n: Vector3Dd = face.getContainingPlane()!.getNormal().normalized();
        let reference: Vector3Dd =
            JavaMath.abs(n.x()) <= JavaMath.abs(n.y()) && JavaMath.abs(n.x()) <= JavaMath.abs(n.z())
                ? new Vector3Dd(1, 0, 0)
                : JavaMath.abs(n.y()) <= JavaMath.abs(n.z())
                  ? new Vector3Dd(0, 1, 0)
                  : new Vector3Dd(0, 0, 1);
        let u: Vector3Dd = reference.crossProduct(n).normalized();
        let v: Vector3Dd = n.crossProduct(u);
        let origin: Vector3Dd = face
            .getBoundariesList()
            .get(0)!
            .getBoundaryStartHalfEdge()!
            .getStartingVertex()
            .getPosition();

        let polygon: Polygon2D = new Polygon2D();
        let ids: ArrayList<number> = new ArrayList<number>();
        for (let l: number = 0; l < face.getBoundariesList().size(); l++) {
            if (l > 0) {
                polygon.nextLoop();
            }
            let start: _PolyhedralBoundedSolidHalfEdge | null = face
                .getBoundariesList()
                .get(l)!
                .getBoundaryStartHalfEdge();
            let current: _PolyhedralBoundedSolidHalfEdge | null = start;
            do {
                if (current === null || current.getStartingVertex() === null) {
                    return;
                }
                let d: Vector3Dd = current.getStartingVertex().getPosition().subtract(origin);
                polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
                ids.add(_WrlGeometryNodeExporter.indexOf(current.getStartingVertex(), points, indexes));
                current = current.next();
            } while (current !== start);
        }
        let triangulator: MonotoneDecompositionTriangulator = new MonotoneDecompositionTriangulator();
        let triangulation: PolygonTriangulation = triangulator.triangulate(polygon);
        for (let k: number = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++) {
            let added: Vector2Dd = triangulation.getVertex(k);
            ids.add(Math.trunc(points.size()));
            points.add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
        }
        for (let t: number = 0; t < triangulation.getTriangleCount(); t++) {
            let triangle: ArrayList<number> = new ArrayList<number>();
            for (let corner: number = 0; corner < 3; corner++) {
                triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
            }
            faces.add(triangle);
        }
    }

    private static indexOf(
        vertex: _PolyhedralBoundedSolidVertex,
        points: ArrayList<Vector3Dd>,
        indexes: Map<_PolyhedralBoundedSolidVertex, number>,
    ): number {
        let known: number | null = indexes.get(vertex) ?? null;
        if (known !== null) {
            return known;
        }
        let index: number = Math.trunc(points.size());
        points.add(vertex.getPosition());
        indexes.set(vertex, index);
        return index;
    }

    /**
    A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    */
    private valuesNode(type: string, field: string, values: ArrayList<number>): WrlNode | null {
        if (values.size() === 0) {
            return null;
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder(type, this.omittingDefaults);
        builder.addNumbers(field, values);
        return builder.build(this.nodes);
    }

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
        return builder.build(this.nodes);
    }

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
        return builder.build(this.nodes);
    }

    private pointSetNode(points: ArrayList<Vector3Dd>, colors: ArrayList<ColorRgb>): WrlNode {
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("PointSet", this.omittingDefaults);
        builder.addNode("coord", this.valuesNode("Coordinate", "point", _WrlGeometryNodeExporter.numbersOf(points))!);
        builder.addNode("color", this.valuesNode("Color", "color", _WrlGeometryNodeExporter.numbersOfColors(colors))!);
        return builder.build(this.nodes);
    }

    /**
    The polygons of the geometry through the map, without attributes; a reflection reverses them
    */
    private polygonsNode(geometry: Geometry, map: Matrix4x4d): WrlNode | null {
        let points: ArrayList<Vector3Dd> = new ArrayList<Vector3Dd>();
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let closed: boolean[] = [false];
        if (!_WrlGeometryNodeExporter.polygonsOf(geometry, points, faces, closed)) {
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
    private meshNode(geometry: Geometry): WrlNode | null {
        let points: ArrayList<number> = new ArrayList<number>();
        let faces: ArrayList<ArrayList<number>> = new ArrayList<ArrayList<number>>();
        let normals: ArrayList<number> = new ArrayList<number>();
        let colors: ArrayList<number> = new ArrayList<number>();
        let uvs: ArrayList<number> = new ArrayList<number>();
        let convex: boolean = true;
        let solid: boolean = true;
        let creaseAngle: number = 0.0;
        let triangles: TriangleMesh | null = geometry instanceof TriangleMesh ? (geometry as TriangleMesh) : null;
        let quads: QuadMesh | null = geometry instanceof QuadMesh ? (geometry as QuadMesh) : null;
        let polygons: PolygonMesh | null = geometry instanceof PolygonMesh ? (geometry as PolygonMesh) : null;
        if (triangles !== null || quads !== null) {
            let vertexCount: number = triangles !== null ? triangles.getNumVertices() : quads!.getNumVertices();
            let corners: number = triangles !== null ? 3 : 4;
            let indexes: Int32Array | null =
                triangles !== null ? triangles.getTriangleIndexes() : quads!.getQuadIndices();
            points = _WrlGeometryNodeExporter.listOf(
                triangles !== null ? triangles.getVertexPositions() : quads!.getVertexPositions(),
            );
            for (let i: number = 0; indexes !== null && i + corners <= indexes.length; i += corners) {
                let face: ArrayList<number> = new ArrayList<number>();
                for (let k: number = 0; k < corners; k++) {
                    face.add(indexes[i + k]!);
                }
                faces.add(face);
            }
            let vertexNormals: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                triangles !== null ? triangles.getVertexNormals() : quads!.getVertexNormals(),
            );
            let vertexColors: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                triangles !== null ? triangles.getVertexColors() : quads!.getVertexColors(),
            );
            let vertexUvs: ArrayList<number> = _WrlGeometryNodeExporter.listOf(
                triangles !== null ? triangles.getVertexUvs() : quads!.getVertexUvs(),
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
        } else if (polygons !== null) {
            for (let v: number = 0; v < polygons.getVertexCount(); v++) {
                let p: Vector3Dd = polygons.getPosition(v);
                points.add(p.x());
                points.add(p.y());
                points.add(p.z());
                if (polygons.hasNormals()) {
                    let n: Vector3Dd = polygons.getNormal(v);
                    normals.add(n.x());
                    normals.add(n.y());
                    normals.add(n.z());
                }
                if (polygons.hasColors()) {
                    let c: ColorRgb = polygons.getColor(v);
                    colors.add(c.r());
                    colors.add(c.g());
                    colors.add(c.b());
                }
                if (polygons.hasUvs()) {
                    let t: Vector2Dd = polygons.getUv(v);
                    uvs.add(t.x());
                    uvs.add(t.y());
                }
            }
            for (let f: number = 0; f < polygons.getFaceCount(); f++) {
                faces.add(polygons.getFace(f));
            }
            convex = polygons.isConvex();
            solid = polygons.isSolid();
            creaseAngle = polygons.getCreaseAngle();
        } else {
            return null;
        }
        return this.faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
    }

    private elevationGridNode(geometry: Geometry): WrlNode {
        let grid: ElevationGridSurface | null =
            geometry instanceof ElevationGridSurface ? (geometry as ElevationGridSurface) : null;
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("ElevationGrid", this.omittingDefaults);
        builder.addNode(
            "color",
            this.valuesNode("Color", "color", _WrlGeometryNodeExporter.numbersOfColors(grid!.getColors()))!,
        );
        builder.addNode(
            "normal",
            this.valuesNode("Normal", "vector", _WrlGeometryNodeExporter.numbersOf(grid!.getNormals()))!,
        );
        builder.addNode(
            "texCoord",
            this.valuesNode(
                "TextureCoordinate",
                "point",
                _WrlGeometryNodeExporter.numbersOf2D(grid!.getTextureCoordinates()),
            )!,
        );
        builder.addNumbers("height", grid!.getHeights());
        builder.addBoolean("ccw", grid!.isCcw());
        builder.addBoolean("colorPerVertex", grid!.isColorPerVertex());
        builder.addNumber("creaseAngle", grid!.getCreaseAngle());
        builder.addBoolean("normalPerVertex", grid!.isNormalPerVertex());
        builder.addBoolean("solid", grid!.isSolid());
        builder.addValue("xDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, grid!.getXDimension()));
        builder.addNumber("xSpacing", grid!.getXSpacing());
        builder.addValue("zDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, grid!.getZDimension()));
        builder.addNumber("zSpacing", grid!.getZSpacing());
        return builder.build(this.nodes);
    }

    private extrusionNode(geometry: Geometry): WrlNode {
        let extrusion: ExtrusionSurface | null =
            geometry instanceof ExtrusionSurface ? (geometry as ExtrusionSurface) : null;
        let orientation: ArrayList<number> = new ArrayList<number>();
        for (let i: number = 0; i < extrusion!.getOrientationAxes().size(); i++) {
            let axis: Vector3Dd = extrusion!.getOrientationAxes().get(i);
            orientation.add(axis.x());
            orientation.add(axis.y());
            orientation.add(axis.z());
            orientation.add(extrusion!.getOrientationAngles().get(i));
        }
        let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Extrusion", this.omittingDefaults);
        builder.addBoolean("beginCap", extrusion!.hasBeginCap());
        builder.addBoolean("ccw", extrusion!.isCcw());
        builder.addBoolean("convex", extrusion!.isConvex());
        builder.addNumber("creaseAngle", extrusion!.getCreaseAngle());
        builder.addNumbers("crossSection", _WrlGeometryNodeExporter.numbersOf2D(extrusion!.getCrossSection()));
        builder.addBoolean("endCap", extrusion!.hasEndCap());
        builder.addNumbers("orientation", orientation);
        builder.addNumbers("scale", _WrlGeometryNodeExporter.numbersOf2D(extrusion!.getScales()));
        builder.addBoolean("solid", extrusion!.isSolid());
        builder.addNumbers("spine", _WrlGeometryNodeExporter.numbersOf(extrusion!.getSpine()));
        return builder.build(this.nodes);
    }

    public constructor(inOmittingDefaults: boolean, inNodes: ArrayList<WrlNode>) {
        this.omittingDefaults = inOmittingDefaults;
        this.nodes = inNodes;
    }

    /**
    The node of a geometry.
    @param local takes the VITRAL geometry to the VRML node: the shape is
    placed by the body placement times its inverse
    @param losses what the node cannot keep
    @return nullptr when the geometry has no node and no polygons
    */
    public exportGeometry(geometry: Geometry, local: Matrix4x4d[], losses: ArrayList<string>): WrlNode | null {
        local[0] = new Matrix4x4d();
        let sphere: Sphere | null = geometry instanceof Sphere ? (geometry as Sphere) : null;
        let box: Box | null = geometry instanceof Box ? (geometry as Box) : null;
        let cone: Cone | null = geometry instanceof Cone ? (geometry as Cone) : null;
        if (sphere !== null) {
            // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
            local[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Sphere", this.omittingDefaults);
            builder.addNumber("radius", sphere.getRadius());
            return builder.build(this.nodes);
        }
        if (box !== null) {
            // A VRML Box is centred on the origin
            local[0] = new Matrix4x4d().translation(box.getCenter().multiply(-1.0));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder("Box", this.omittingDefaults);
            builder.addVector("size", box.getSize());
            return builder.build(this.nodes);
        }
        let cylinder: boolean =
            cone !== null && cone.getBottomRadius() > 0.0 && cone.getTopRadius() === cone.getBottomRadius();
        let pointed: boolean = cone !== null && cone.getBottomRadius() > 0.0 && cone.getTopRadius() === 0.0;
        if (cylinder || pointed) {
            // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
            local[0] = new Matrix4x4d()
                .axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -cone!.getHeight() / 2.0));
            let builder: _WrlNodeBuilder = new _WrlNodeBuilder(cylinder ? "Cylinder" : "Cone", this.omittingDefaults);
            builder.addNumber(cylinder ? "radius" : "bottomRadius", cone!.getBottomRadius());
            builder.addNumber("height", cone!.getHeight());
            builder.addBoolean("side", cone!.hasSide());
            builder.addBoolean("bottom", cone!.hasBottom());
            if (cylinder) {
                builder.addBoolean("top", cone!.hasTop());
            }
            return builder.build(this.nodes);
        }
        let mesh: WrlNode | null = this.meshNode(geometry);
        if (mesh !== null) {
            return mesh;
        }
        if ((geometry instanceof ElevationGridSurface ? (geometry as ElevationGridSurface) : null) !== null) {
            return this.elevationGridNode(geometry);
        }
        if ((geometry instanceof ExtrusionSurface ? (geometry as ExtrusionSurface) : null) !== null) {
            return this.extrusionNode(geometry);
        }
        let lines: PolylineSet | null = geometry instanceof PolylineSet ? (geometry as PolylineSet) : null;
        if (lines !== null) {
            return this.lineSetNode(
                lines.getPoints(),
                lines.getPolylines(),
                lines.getColors(),
                lines.isColorPerVertex(),
            );
        }
        let cloud: PointCloud | null = geometry instanceof PointCloud ? (geometry as PointCloud) : null;
        if (cloud !== null) {
            return this.pointSetNode(cloud.getPoints(), cloud.getColors());
        }
        let polygons: WrlNode | null = this.polygonsNode(geometry, new Matrix4x4d());
        losses.add(
            polygons !== null
                ? String(cone !== null ? "a truncated Cone" : "a geometry with no VRML node") +
                      " is written as an IndexedFaceSet of its polygons"
                : String("a geometry with no VRML node and no polygons is left out"),
        );
        return polygons;
    }

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    public exportPlaced(geometry: Geometry, placement: Matrix4x4d): WrlNode | null {
        let lines: PolylineSet | null = geometry instanceof PolylineSet ? (geometry as PolylineSet) : null;
        if (lines !== null) {
            return this.lineSetNode(
                _WrlGeometryNodeExporter.mapped(lines.getPoints(), placement),
                lines.getPolylines(),
                lines.getColors(),
                lines.isColorPerVertex(),
            );
        }
        let cloud: PointCloud | null = geometry instanceof PointCloud ? (geometry as PointCloud) : null;
        if (cloud !== null) {
            return this.pointSetNode(_WrlGeometryNodeExporter.mapped(cloud.getPoints(), placement), cloud.getColors());
        }
        return this.polygonsNode(geometry, placement);
    }
}
