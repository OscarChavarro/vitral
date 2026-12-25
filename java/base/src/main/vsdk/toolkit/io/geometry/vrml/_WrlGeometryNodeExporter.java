//= Values ====================================================================
//= Nodes =====================================================================
//= Polygons ==================================================================
//= Geometry ==================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import java.util.IdentityHashMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.curve.PolylineSet;
import vsdk.toolkit.environment.geometry.geometricProcessing.GeometryTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition.MonotoneDecompositionTriangulator;
import vsdk.toolkit.environment.geometry.point.PointCloud;
import vsdk.toolkit.environment.geometry.surface.ElevationGridSurface;
import vsdk.toolkit.environment.geometry.surface.ExtrusionSurface;
import vsdk.toolkit.environment.geometry.surface.PolygonMesh;
import vsdk.toolkit.environment.geometry.surface.PolygonalSurface;
import vsdk.toolkit.environment.geometry.surface.QuadMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.geometry.volume.Volume;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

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
public class _WrlGeometryNodeExporter {
    private boolean omittingDefaults;

    private ArrayList<WrlNode> nodes;

    private static ArrayList<Double> numbersOf(ArrayList<Vector3Dd> vectors)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        for ( int i = 0; i < vectors.size(); i++ ) {
            numbers.add(vectors.get(i).x());
            numbers.add(vectors.get(i).y());
            numbers.add(vectors.get(i).z());
        }
        return numbers;
    }

    // C++ port note: overloads of numbersOf there, which have the same
    // erasure here
    private static ArrayList<Double> numbersOf2D(ArrayList<Vector2Dd> vectors)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        for ( int i = 0; i < vectors.size(); i++ ) {
            numbers.add(vectors.get(i).x());
            numbers.add(vectors.get(i).y());
        }
        return numbers;
    }

    private static ArrayList<Double> numbersOfColors(ArrayList<ColorRgb> colors)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        for ( int i = 0; i < colors.size(); i++ ) {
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
    private static ArrayList<Double> listOf(double[] values)
    {
        ArrayList<Double> list = new ArrayList<Double>();
        for ( int i = 0; values != null && i < values.length; i++ ) {
            list.add(values[i]);
        }
        return list;
    }

    /**
    Index lists one after the other, each one ended by -1
    */
    private static ArrayList<Double> indexesOf(ArrayList<ArrayList<Integer> > lists)
    {
        ArrayList<Double> numbers = new ArrayList<Double>();
        for ( int i = 0; i < lists.size(); i++ ) {
            for ( int j = 0; j < lists.get(i).size(); j++ ) {
                numbers.add((double)lists.get(i).get(j));
            }
            numbers.add(-1.0);
        }
        return numbers;
    }

    private static ArrayList<Vector3Dd> mapped(ArrayList<Vector3Dd> points, Matrix4x4d map)
    {
        ArrayList<Vector3Dd> result = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < points.size(); i++ ) {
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
    private static boolean polygonsOf(Geometry geometry, ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > faces, boolean[] closed)
    {
        TriangleMesh triangles = (geometry instanceof TriangleMesh ? (TriangleMesh)(geometry) : null);
        QuadMesh quads = (geometry instanceof QuadMesh ? (QuadMesh)(geometry) : null);
        PolygonMesh polygons = (geometry instanceof PolygonMesh ? (PolygonMesh)(geometry) : null);
        PolygonalSurface surface = (geometry instanceof PolygonalSurface ? (PolygonalSurface)(geometry) : null);
        Volume volume = (geometry instanceof Volume ? (Volume)(geometry) : null);
        closed[0] = volume != null;
        if ( triangles != null || quads != null ) {
            double[] positions = triangles != null ? triangles.getVertexPositions() :
                quads.getVertexPositions();
            int corners = triangles != null ? 3 : 4;
            int[] indexes = triangles != null ? triangles.getTriangleIndexes() :
                quads.getQuadIndices();
            for ( int i = 0; positions != null && i + 2 < positions.length; i += 3 ) {
                points.add(new Vector3Dd(positions[i], positions[i + 1], positions[i + 2]));
            }
            for ( int i = 0; indexes != null && i + corners <= indexes.length; i += corners ) {
                ArrayList<Integer> face = new ArrayList<Integer>();
                for ( int k = 0; k < corners; k++ ) {
                    face.add(indexes[i + k]);
                }
                faces.add(face);
            }
        } else if ( polygons != null ) {
            for ( int v = 0; v < polygons.getVertexCount(); v++ ) {
                points.add(polygons.getPosition(v));
            }
            for ( int f = 0; f < polygons.getFaceCount(); f++ ) {
                faces.add(polygons.getFace(f));
            }
        } else if ( surface != null || volume != null ) {
            PolyhedralBoundedSolid solid = surface != null ? surface.exportToPolyhedralBoundedSolid() :
                volume.exportToPolyhedralBoundedSolid();
            if ( solid != null ) {
                addBrepPolygons(solid, points, faces);
            }
        } else {
            TriangleMeshGroup group = GeometryTriangulator.exportToTriangleMeshGroup(geometry);
            if ( group != null ) {
                for ( int m = 0; m < group.getMeshes().size(); m++ ) {
                    ArrayList<ArrayList<Integer> > meshFaces = new ArrayList<ArrayList<Integer> >();
                    ArrayList<Vector3Dd> meshPoints = new ArrayList<Vector3Dd>();
                    boolean[] meshClosed = {false};
                    polygonsOf(group.getMeshes().get(m), meshPoints, meshFaces, meshClosed);
                    int offset = (int)points.size();
                    points.addAll(meshPoints);
                    for ( int f = 0; f < meshFaces.size(); f++ ) {
                        ArrayList<Integer> face = new ArrayList<Integer>();
                        for ( int k = 0; k < meshFaces.get(f).size(); k++ ) {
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
    private static void addBrepPolygons(PolyhedralBoundedSolid solid, ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > faces)
    {
        IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexes = new IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer>();
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( face.getBoundariesList().size() == 0 || face.getContainingPlane() == null ) {
                continue;
            }
            if ( face.getBoundariesList().size() > 1 ) {
                addTriangulatedFace(face, points, faces, indexes);
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge start = face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge current = start;
            ArrayList<Integer> polygon = new ArrayList<Integer>();
            do {
                if ( current == null || current.getStartingVertex() == null ) {
                    polygon.clear();
                    break;
                }
                polygon.add(indexOf(current.getStartingVertex(), points, indexes));
                current = current.next();
            } while ( current != start );
            if ( polygon.size() >= 3 ) {
                faces.add(polygon);
            }
        }
    }

    private static void addTriangulatedFace(_PolyhedralBoundedSolidFace face, ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > faces, IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexes)
    {
        // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
        Vector3Dd n = face.getContainingPlane().getNormal().normalized();
        Vector3Dd reference = Math.abs(n.x()) <= Math.abs(n.y()) && Math.abs(n.x()) <= Math.abs(n.z()) ?
            new Vector3Dd(1, 0, 0) : (Math.abs(n.y()) <= Math.abs(n.z()) ? new Vector3Dd(0, 1, 0) : new Vector3Dd(0, 0, 1));
        Vector3Dd u = reference.crossProduct(n).normalized();
        Vector3Dd v = n.crossProduct(u);
        Vector3Dd origin = face.getBoundariesList().get(0).getBoundaryStartHalfEdge().getStartingVertex().getPosition();

        Polygon2D polygon = new Polygon2D();
        ArrayList<Integer> ids = new ArrayList<Integer>();
        for ( int l = 0; l < face.getBoundariesList().size(); l++ ) {
            if ( l > 0 ) {
                polygon.nextLoop();
            }
            _PolyhedralBoundedSolidHalfEdge start = face.getBoundariesList().get(l).getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge current = start;
            do {
                if ( current == null || current.getStartingVertex() == null ) {
                    return;
                }
                Vector3Dd d = current.getStartingVertex().getPosition().subtract(origin);
                polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
                ids.add(indexOf(current.getStartingVertex(), points, indexes));
                current = current.next();
            } while ( current != start );
        }
        MonotoneDecompositionTriangulator triangulator = new MonotoneDecompositionTriangulator();
        PolygonTriangulation triangulation = triangulator.triangulate(polygon);
        for ( int k = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++ ) {
            Vector2Dd added = triangulation.getVertex(k);
            ids.add((int)points.size());
            points.add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
        }
        for ( int t = 0; t < triangulation.getTriangleCount(); t++ ) {
            ArrayList<Integer> triangle = new ArrayList<Integer>();
            for ( int corner = 0; corner < 3; corner++ ) {
                triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
            }
            faces.add(triangle);
        }
    }

    private static int indexOf(_PolyhedralBoundedSolidVertex vertex, ArrayList<Vector3Dd> points, IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexes)
    {
        Integer known = indexes.get(vertex);
        if ( known != null ) {
            return known;
        }
        int index = (int)points.size();
        points.add(vertex.getPosition());
        indexes.put(vertex, index);
        return index;
    }

    /**
    A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    */
    private WrlNode valuesNode(String type, String field, ArrayList<Double> values)
    {
        if ( values.size() == 0 ) {
            return null;
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder(type, omittingDefaults);
        builder.addNumbers(field, values);
        return builder.build(nodes);
    }

    private WrlNode faceSetNode(ArrayList<Double> points, ArrayList<ArrayList<Integer> > faces, ArrayList<Double> normals, ArrayList<Double> colors, ArrayList<Double> uvs, boolean convex, boolean solid, double creaseAngle)
    {
        // Normals, colors and texture coordinates per vertex, indexed as the points (6.23)
        _WrlNodeBuilder builder = new _WrlNodeBuilder("IndexedFaceSet", omittingDefaults);
        builder.addNode("coord", valuesNode("Coordinate", "point", points));
        builder.addNumbers("coordIndex", indexesOf(faces));
        builder.addNode("normal", valuesNode("Normal", "vector", normals));
        builder.addNode("color", valuesNode("Color", "color", colors));
        builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", uvs));
        builder.addBoolean("convex", convex);
        builder.addBoolean("solid", solid);
        builder.addNumber("creaseAngle", creaseAngle);
        return builder.build(nodes);
    }

    private WrlNode lineSetNode(ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > polylines, ArrayList<ColorRgb> colors, boolean colorPerVertex)
    {
        // Colors per point, or per polyline, without colorIndex (6.24)
        _WrlNodeBuilder builder = new _WrlNodeBuilder("IndexedLineSet", omittingDefaults);
        builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
        builder.addNumbers("coordIndex", indexesOf(polylines));
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(colors)));
        builder.addBoolean("colorPerVertex", colorPerVertex);
        return builder.build(nodes);
    }

    private WrlNode pointSetNode(ArrayList<Vector3Dd> points, ArrayList<ColorRgb> colors)
    {
        _WrlNodeBuilder builder = new _WrlNodeBuilder("PointSet", omittingDefaults);
        builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(colors)));
        return builder.build(nodes);
    }

    /**
    The polygons of the geometry through the map, without attributes; a reflection reverses them
    */
    private WrlNode polygonsNode(Geometry geometry, Matrix4x4d map)
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        boolean[] closed = {false};
        if ( !polygonsOf(geometry, points, faces, closed) ) {
            return null;
        }
        boolean reversed = map.determinant() < 0.0;
        boolean triangles = true;
        for ( int f = 0; f < faces.size(); f++ ) {
            triangles = triangles && faces.get(f).size() == 3;
            if ( reversed ) {
                ArrayList<Integer> face = new ArrayList<Integer>();
                for ( int k = faces.get(f).size() - 1; k >= 0; k-- ) {
                    face.add(faces.get(f).get(k));
                }
                faces.set(f, face);
            }
        }
        return faceSetNode(numbersOf(mapped(points, map)), faces, new ArrayList<Double>(),
            new ArrayList<Double>(), new ArrayList<Double>(), triangles, closed[0], 0.0);
    }

    /**
    TriangleMesh, QuadMesh or PolygonMesh; nullptr for any other geometry
    */
    private WrlNode meshNode(Geometry geometry)
    {
        ArrayList<Double> points = new ArrayList<Double>();
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        ArrayList<Double> normals = new ArrayList<Double>();
        ArrayList<Double> colors = new ArrayList<Double>();
        ArrayList<Double> uvs = new ArrayList<Double>();
        boolean convex = true;
        boolean solid = true;
        double creaseAngle = 0.0;
        TriangleMesh triangles = (geometry instanceof TriangleMesh ? (TriangleMesh)(geometry) : null);
        QuadMesh quads = (geometry instanceof QuadMesh ? (QuadMesh)(geometry) : null);
        PolygonMesh polygons = (geometry instanceof PolygonMesh ? (PolygonMesh)(geometry) : null);
        if ( triangles != null || quads != null ) {
            int vertexCount = triangles != null ? triangles.getNumVertices() : quads.getNumVertices();
            int corners = triangles != null ? 3 : 4;
            int[] indexes = triangles != null ? triangles.getTriangleIndexes() :
                quads.getQuadIndices();
            points = listOf(triangles != null ? triangles.getVertexPositions() : quads.getVertexPositions());
            for ( int i = 0; indexes != null && i + corners <= indexes.length; i += corners ) {
                ArrayList<Integer> face = new ArrayList<Integer>();
                for ( int k = 0; k < corners; k++ ) {
                    face.add(indexes[i + k]);
                }
                faces.add(face);
            }
            ArrayList<Double> vertexNormals = listOf(triangles != null ? triangles.getVertexNormals() :
                quads.getVertexNormals());
            ArrayList<Double> vertexColors = listOf(triangles != null ? triangles.getVertexColors() :
                quads.getVertexColors());
            ArrayList<Double> vertexUvs = listOf(triangles != null ? triangles.getVertexUvs() :
                quads.getVertexUvs());
            if ( vertexNormals.size() == 3L * vertexCount ) {
                normals = vertexNormals;
            }
            if ( vertexColors.size() == 3L * vertexCount ) {
                colors = vertexColors;
            }
            if ( vertexUvs.size() == 2L * vertexCount ) {
                uvs = vertexUvs;
            }
        } else if ( polygons != null ) {
            for ( int v = 0; v < polygons.getVertexCount(); v++ ) {
                Vector3Dd p = polygons.getPosition(v);
                points.add(p.x());
                points.add(p.y());
                points.add(p.z());
                if ( polygons.hasNormals() ) {
                    Vector3Dd n = polygons.getNormal(v);
                    normals.add(n.x());
                    normals.add(n.y());
                    normals.add(n.z());
                }
                if ( polygons.hasColors() ) {
                    ColorRgb c = polygons.getColor(v);
                    colors.add(c.r());
                    colors.add(c.g());
                    colors.add(c.b());
                }
                if ( polygons.hasUvs() ) {
                    Vector2Dd t = polygons.getUv(v);
                    uvs.add(t.x());
                    uvs.add(t.y());
                }
            }
            for ( int f = 0; f < polygons.getFaceCount(); f++ ) {
                faces.add(polygons.getFace(f));
            }
            convex = polygons.isConvex();
            solid = polygons.isSolid();
            creaseAngle = polygons.getCreaseAngle();
        } else {
            return null;
        }
        return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
    }

    private WrlNode elevationGridNode(Geometry geometry)
    {
        ElevationGridSurface grid = (geometry instanceof ElevationGridSurface ? (ElevationGridSurface)(geometry) : null);
        _WrlNodeBuilder builder = new _WrlNodeBuilder("ElevationGrid", omittingDefaults);
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(grid.getColors())));
        builder.addNode("normal", valuesNode("Normal", "vector", numbersOf(grid.getNormals())));
        builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", numbersOf2D(grid.getTextureCoordinates())));
        builder.addNumbers("height", grid.getHeights());
        builder.addBoolean("ccw", grid.isCcw());
        builder.addBoolean("colorPerVertex", grid.isColorPerVertex());
        builder.addNumber("creaseAngle", grid.getCreaseAngle());
        builder.addBoolean("normalPerVertex", grid.isNormalPerVertex());
        builder.addBoolean("solid", grid.isSolid());
        builder.addValue("xDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, grid.getXDimension()));
        builder.addNumber("xSpacing", grid.getXSpacing());
        builder.addValue("zDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, grid.getZDimension()));
        builder.addNumber("zSpacing", grid.getZSpacing());
        return builder.build(nodes);
    }

    private WrlNode extrusionNode(Geometry geometry)
    {
        ExtrusionSurface extrusion = (geometry instanceof ExtrusionSurface ? (ExtrusionSurface)(geometry) : null);
        ArrayList<Double> orientation = new ArrayList<Double>();
        for ( int i = 0; i < extrusion.getOrientationAxes().size(); i++ ) {
            Vector3Dd axis = extrusion.getOrientationAxes().get(i);
            orientation.add(axis.x());
            orientation.add(axis.y());
            orientation.add(axis.z());
            orientation.add(extrusion.getOrientationAngles().get(i));
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Extrusion", omittingDefaults);
        builder.addBoolean("beginCap", extrusion.hasBeginCap());
        builder.addBoolean("ccw", extrusion.isCcw());
        builder.addBoolean("convex", extrusion.isConvex());
        builder.addNumber("creaseAngle", extrusion.getCreaseAngle());
        builder.addNumbers("crossSection", numbersOf2D(extrusion.getCrossSection()));
        builder.addBoolean("endCap", extrusion.hasEndCap());
        builder.addNumbers("orientation", orientation);
        builder.addNumbers("scale", numbersOf2D(extrusion.getScales()));
        builder.addBoolean("solid", extrusion.isSolid());
        builder.addNumbers("spine", numbersOf(extrusion.getSpine()));
        return builder.build(nodes);
    }

    public _WrlGeometryNodeExporter(boolean inOmittingDefaults, ArrayList<WrlNode> inNodes)
    {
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
    public WrlNode exportGeometry(Geometry geometry, Matrix4x4d[] local, ArrayList<String> losses)
    {
        local[0] = new Matrix4x4d();
        Sphere sphere = (geometry instanceof Sphere ? (Sphere)(geometry) : null);
        Box box = (geometry instanceof Box ? (Box)(geometry) : null);
        Cone cone = (geometry instanceof Cone ? (Cone)(geometry) : null);
        if ( sphere != null ) {
            // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
            local[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            _WrlNodeBuilder builder = new _WrlNodeBuilder("Sphere", omittingDefaults);
            builder.addNumber("radius", sphere.getRadius());
            return builder.build(nodes);
        }
        if ( box != null ) {
            // A VRML Box is centred on the origin
            local[0] = new Matrix4x4d().translation(box.getCenter().multiply(-1.0));
            _WrlNodeBuilder builder = new _WrlNodeBuilder("Box", omittingDefaults);
            builder.addVector("size", box.getSize());
            return builder.build(nodes);
        }
        boolean cylinder = cone != null && cone.getBottomRadius() > 0.0 &&
            cone.getTopRadius() == cone.getBottomRadius();
        boolean pointed = cone != null && cone.getBottomRadius() > 0.0 && cone.getTopRadius() == 0.0;
        if ( cylinder || pointed ) {
            // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
            local[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -cone.getHeight() / 2.0));
            _WrlNodeBuilder builder = new _WrlNodeBuilder(cylinder ? "Cylinder" : "Cone", omittingDefaults);
            builder.addNumber(cylinder ? "radius" : "bottomRadius", cone.getBottomRadius());
            builder.addNumber("height", cone.getHeight());
            builder.addBoolean("side", cone.hasSide());
            builder.addBoolean("bottom", cone.hasBottom());
            if ( cylinder ) {
                builder.addBoolean("top", cone.hasTop());
            }
            return builder.build(nodes);
        }
        WrlNode mesh = meshNode(geometry);
        if ( mesh != null ) {
            return mesh;
        }
        if ( (geometry instanceof ElevationGridSurface ? (ElevationGridSurface)(geometry) : null) != null ) {
            return elevationGridNode(geometry);
        }
        if ( (geometry instanceof ExtrusionSurface ? (ExtrusionSurface)(geometry) : null) != null ) {
            return extrusionNode(geometry);
        }
        PolylineSet lines = (geometry instanceof PolylineSet ? (PolylineSet)(geometry) : null);
        if ( lines != null ) {
            return lineSetNode(lines.getPoints(), lines.getPolylines(), lines.getColors(), lines.isColorPerVertex());
        }
        PointCloud cloud = (geometry instanceof PointCloud ? (PointCloud)(geometry) : null);
        if ( cloud != null ) {
            return pointSetNode(cloud.getPoints(), cloud.getColors());
        }
        WrlNode polygons = polygonsNode(geometry, new Matrix4x4d());
        losses.add(polygons != null ?
            String.valueOf(cone != null ? "a truncated Cone" : "a geometry with no VRML node") +
                " is written as an IndexedFaceSet of its polygons" :
            String.valueOf("a geometry with no VRML node and no polygons is left out"));
        return polygons;
    }

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    public WrlNode exportPlaced(Geometry geometry, Matrix4x4d placement)
    {
        PolylineSet lines = (geometry instanceof PolylineSet ? (PolylineSet)(geometry) : null);
        if ( lines != null ) {
            return lineSetNode(mapped(lines.getPoints(), placement), lines.getPolylines(), lines.getColors(),
                lines.isColorPerVertex());
        }
        PointCloud cloud = (geometry instanceof PointCloud ? (PointCloud)(geometry) : null);
        if ( cloud != null ) {
            return pointSetNode(mapped(cloud.getPoints(), placement), cloud.getColors());
        }
        return polygonsNode(geometry, placement);
    }
}
