//= Values ====================================================================
//= Nodes =====================================================================
//= Polygons ==================================================================
//= Geometry ==================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import java.util.IdentityHashMap;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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

    /// BORROW: node list of the `WrlSceneExporter` that holds this object; must outlive it.
    private ArrayList<WrlNode> nodesRef;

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
    @param closedRef true for the boundary of a volume
    @return false when it has none
    */
    /// BORROW: `geometryRef`, `pointsRef`, `facesRef`, `closedRef`: valid during the call.
    private static boolean polygonsOf(Geometry geometryRef, ArrayList<Vector3Dd> pointsRef, ArrayList<ArrayList<Integer> > facesRef, boolean[] closedRef)
    {
        /// BORROW: parameter `geometryRef`; valid in this method.
        TriangleMesh trianglesRef = (geometryRef instanceof TriangleMesh ? (TriangleMesh)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        QuadMesh quadsRef = (geometryRef instanceof QuadMesh ? (QuadMesh)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        PolygonMesh polygonsRef = (geometryRef instanceof PolygonMesh ? (PolygonMesh)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        PolygonalSurface surfaceRef = (geometryRef instanceof PolygonalSurface ? (PolygonalSurface)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        Volume volumeRef = (geometryRef instanceof Volume ? (Volume)(geometryRef) : null);
        closedRef[0] = volumeRef != null;
        if ( trianglesRef != null || quadsRef != null ) {
            double[] positions = trianglesRef != null ? trianglesRef.getVertexPositions() :
                quadsRef.getVertexPositions();
            int corners = trianglesRef != null ? 3 : 4;
            int[] indexes = trianglesRef != null ? trianglesRef.getTriangleIndexes() :
                quadsRef.getQuadIndices();
            for ( int i = 0; positions != null && i + 2 < positions.length; i += 3 ) {
                pointsRef.add(new Vector3Dd(positions[i], positions[i + 1], positions[i + 2]));
            }
            for ( int i = 0; indexes != null && i + corners <= indexes.length; i += corners ) {
                ArrayList<Integer> face = new ArrayList<Integer>();
                for ( int k = 0; k < corners; k++ ) {
                    face.add(indexes[i + k]);
                }
                facesRef.add(face);
            }
        } else if ( polygonsRef != null ) {
            for ( int v = 0; v < polygonsRef.getVertexCount(); v++ ) {
                pointsRef.add(polygonsRef.getPosition(v));
            }
            for ( int f = 0; f < polygonsRef.getFaceCount(); f++ ) {
                facesRef.add(polygonsRef.getFace(f));
            }
        } else if ( surfaceRef != null || volumeRef != null ) {
            if ( geometryRef instanceof PolyhedralBoundedSolid ) {
                addBrepPolygons((PolyhedralBoundedSolid)geometryRef, pointsRef, facesRef);
            } else {
                /// OWN: used only in this method; released at its end; may be null.
                PolyhedralBoundedSolid solid = surfaceRef != null ? surfaceRef.exportToPolyhedralBoundedSolid() :
                    volumeRef.exportToPolyhedralBoundedSolid();
                if ( solid != null ) {
                    addBrepPolygons(solid, pointsRef, facesRef);
                }
            }
        } else {
            TriangleMeshGroup group = GeometryTriangulator.exportToTriangleMeshGroup(geometryRef);
            if ( group != null ) {
                for ( int m = 0; m < group.getMeshes().size(); m++ ) {
                    ArrayList<ArrayList<Integer> > meshFaces = new ArrayList<ArrayList<Integer> >();
                    ArrayList<Vector3Dd> meshPoints = new ArrayList<Vector3Dd>();
                    boolean[] meshClosed = {false};
                    polygonsOf(group.getMeshes().get(m), meshPoints, meshFaces, meshClosed);
                    int offset = (int)pointsRef.size();
                    pointsRef.addAll(meshPoints);
                    for ( int f = 0; f < meshFaces.size(); f++ ) {
                        ArrayList<Integer> face = new ArrayList<Integer>();
                        for ( int k = 0; k < meshFaces.get(f).size(); k++ ) {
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
    /// BORROW: `solidRef`, `pointsRef`, `facesRef`: valid during the call.
    private static void addBrepPolygons(PolyhedralBoundedSolid solidRef, ArrayList<Vector3Dd> pointsRef, ArrayList<ArrayList<Integer> > facesRef)
    {
        IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexes = new IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer>();
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( faceRef.getBoundariesList().size() == 0 || faceRef.getContainingPlane() == null ) {
                continue;
            }
            if ( faceRef.getBoundariesList().size() > 1 ) {
                addTriangulatedFace(faceRef, pointsRef, facesRef, indexes);
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef = faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge currentRef = startRef;
            ArrayList<Integer> polygon = new ArrayList<Integer>();
            do {
                if ( currentRef == null || currentRef.getStartingVertex() == null ) {
                    polygon.clear();
                    break;
                }
                polygon.add(indexOf(currentRef.getStartingVertex(), pointsRef, indexes));
                currentRef = currentRef.next();
            } while ( currentRef != startRef );
            if ( polygon.size() >= 3 ) {
                facesRef.add(polygon);
            }
        }
    }

    /// BORROW: `faceRef`, `pointsRef`, `facesRef`, `indexesRef`: valid during the call.
    private static void addTriangulatedFace(_PolyhedralBoundedSolidFace faceRef, ArrayList<Vector3Dd> pointsRef, ArrayList<ArrayList<Integer> > facesRef, IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexesRef)
    {
        // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
        Vector3Dd n = faceRef.getContainingPlane().getNormal().normalized();
        Vector3Dd reference = Math.abs(n.x()) <= Math.abs(n.y()) && Math.abs(n.x()) <= Math.abs(n.z()) ?
            new Vector3Dd(1, 0, 0) : (Math.abs(n.y()) <= Math.abs(n.z()) ? new Vector3Dd(0, 1, 0) : new Vector3Dd(0, 0, 1));
        Vector3Dd u = reference.crossProduct(n).normalized();
        Vector3Dd v = n.crossProduct(u);
        Vector3Dd origin = faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge().getStartingVertex().getPosition();

        Polygon2D polygon = new Polygon2D();
        ArrayList<Integer> ids = new ArrayList<Integer>();
        for ( int l = 0; l < faceRef.getBoundariesList().size(); l++ ) {
            if ( l > 0 ) {
                polygon.nextLoop();
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef = faceRef.getBoundariesList().get(l).getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge currentRef = startRef;
            do {
                if ( currentRef == null || currentRef.getStartingVertex() == null ) {
                    return;
                }
                Vector3Dd d = currentRef.getStartingVertex().getPosition().subtract(origin);
                polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
                ids.add(indexOf(currentRef.getStartingVertex(), pointsRef, indexesRef));
                currentRef = currentRef.next();
            } while ( currentRef != startRef );
        }
        MonotoneDecompositionTriangulator triangulator = new MonotoneDecompositionTriangulator();
        PolygonTriangulation triangulation = triangulator.triangulate(polygon);
        for ( int k = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++ ) {
            Vector2Dd added = triangulation.getVertex(k);
            ids.add((int)pointsRef.size());
            pointsRef.add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
        }
        for ( int t = 0; t < triangulation.getTriangleCount(); t++ ) {
            ArrayList<Integer> triangle = new ArrayList<Integer>();
            for ( int corner = 0; corner < 3; corner++ ) {
                triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
            }
            facesRef.add(triangle);
        }
    }

    /// ARENA: `vertexRef`: vertex of the `verticesList` of the solid; also a key of the indexes
    /// during the export.
    /// BORROW: `pointsRef`, `indexesRef`: valid during the call.
    private static int indexOf(_PolyhedralBoundedSolidVertex vertexRef, ArrayList<Vector3Dd> pointsRef, IdentityHashMap<_PolyhedralBoundedSolidVertex, Integer> indexesRef)
    {
        Integer known = indexesRef.get(vertexRef);
        if ( known != null ) {
            return known;
        }
        int index = (int)pointsRef.size();
        pointsRef.add(vertexRef.getPosition());
        indexesRef.put(vertexRef, index);
        return index;
    }

    /**
    A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    */
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be
    /// null.
    private WrlNode valuesNode(String type, String field, ArrayList<Double> values)
    {
        if ( values.size() == 0 ) {
            return null;
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder(type, omittingDefaults);
        builder.addNumbers(field, values);
        return builder.build(nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document.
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
        return builder.build(nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document.
    private WrlNode lineSetNode(ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > polylines, ArrayList<ColorRgb> colors, boolean colorPerVertex)
    {
        // Colors per point, or per polyline, without colorIndex (6.24)
        _WrlNodeBuilder builder = new _WrlNodeBuilder("IndexedLineSet", omittingDefaults);
        builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
        builder.addNumbers("coordIndex", indexesOf(polylines));
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(colors)));
        builder.addBoolean("colorPerVertex", colorPerVertex);
        return builder.build(nodesRef);
    }

    /// ARENA (return): node of the `nodesRef` list; released with the exported document.
    private WrlNode pointSetNode(ArrayList<Vector3Dd> points, ArrayList<ColorRgb> colors)
    {
        _WrlNodeBuilder builder = new _WrlNodeBuilder("PointSet", omittingDefaults);
        builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(colors)));
        return builder.build(nodesRef);
    }

    /**
    The polygons of the geometry through the map, without attributes; a reflection reverses them
    */
    /// BORROW: `geometryRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be
    /// null.
    private WrlNode polygonsNode(Geometry geometryRef, Matrix4x4d map)
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        boolean[] closed = {false};
        if ( !polygonsOf(geometryRef, points, faces, closed) ) {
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
    /// BORROW: `geometryRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be
    /// null.
    private WrlNode meshNode(Geometry geometryRef)
    {
        ArrayList<Double> points = new ArrayList<Double>();
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        ArrayList<Double> normals = new ArrayList<Double>();
        ArrayList<Double> colors = new ArrayList<Double>();
        ArrayList<Double> uvs = new ArrayList<Double>();
        boolean convex = true;
        boolean solid = true;
        double creaseAngle = 0.0;
        /// BORROW: parameter `geometryRef`; valid in this method.
        TriangleMesh trianglesRef = (geometryRef instanceof TriangleMesh ? (TriangleMesh)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        QuadMesh quadsRef = (geometryRef instanceof QuadMesh ? (QuadMesh)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        PolygonMesh polygonsRef = (geometryRef instanceof PolygonMesh ? (PolygonMesh)(geometryRef) : null);
        if ( trianglesRef != null || quadsRef != null ) {
            int vertexCount = trianglesRef != null ? trianglesRef.getNumVertices() : quadsRef.getNumVertices();
            int corners = trianglesRef != null ? 3 : 4;
            int[] indexes = trianglesRef != null ? trianglesRef.getTriangleIndexes() :
                quadsRef.getQuadIndices();
            points = listOf(trianglesRef != null ? trianglesRef.getVertexPositions() : quadsRef.getVertexPositions());
            for ( int i = 0; indexes != null && i + corners <= indexes.length; i += corners ) {
                ArrayList<Integer> face = new ArrayList<Integer>();
                for ( int k = 0; k < corners; k++ ) {
                    face.add(indexes[i + k]);
                }
                faces.add(face);
            }
            ArrayList<Double> vertexNormals = listOf(trianglesRef != null ? trianglesRef.getVertexNormals() :
                quadsRef.getVertexNormals());
            ArrayList<Double> vertexColors = listOf(trianglesRef != null ? trianglesRef.getVertexColors() :
                quadsRef.getVertexColors());
            ArrayList<Double> vertexUvs = listOf(trianglesRef != null ? trianglesRef.getVertexUvs() :
                quadsRef.getVertexUvs());
            if ( vertexNormals.size() == 3L * vertexCount ) {
                normals = vertexNormals;
            }
            if ( vertexColors.size() == 3L * vertexCount ) {
                colors = vertexColors;
            }
            if ( vertexUvs.size() == 2L * vertexCount ) {
                uvs = vertexUvs;
            }
        } else if ( polygonsRef != null ) {
            for ( int v = 0; v < polygonsRef.getVertexCount(); v++ ) {
                Vector3Dd p = polygonsRef.getPosition(v);
                points.add(p.x());
                points.add(p.y());
                points.add(p.z());
                if ( polygonsRef.hasNormals() ) {
                    Vector3Dd n = polygonsRef.getNormal(v);
                    normals.add(n.x());
                    normals.add(n.y());
                    normals.add(n.z());
                }
                if ( polygonsRef.hasColors() ) {
                    ColorRgb c = polygonsRef.getColor(v);
                    colors.add(c.r());
                    colors.add(c.g());
                    colors.add(c.b());
                }
                if ( polygonsRef.hasUvs() ) {
                    Vector2Dd t = polygonsRef.getUv(v);
                    uvs.add(t.x());
                    uvs.add(t.y());
                }
            }
            for ( int f = 0; f < polygonsRef.getFaceCount(); f++ ) {
                faces.add(polygonsRef.getFace(f));
            }
            convex = polygonsRef.isConvex();
            solid = polygonsRef.isSolid();
            creaseAngle = polygonsRef.getCreaseAngle();
        } else {
            return null;
        }
        return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
    }

    /// BORROW: `geometryRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document.
    private WrlNode elevationGridNode(Geometry geometryRef)
    {
        /// BORROW: parameter `geometryRef`; valid in this method.
        ElevationGridSurface gridRef = (geometryRef instanceof ElevationGridSurface ? (ElevationGridSurface)(geometryRef) : null);
        _WrlNodeBuilder builder = new _WrlNodeBuilder("ElevationGrid", omittingDefaults);
        builder.addNode("color", valuesNode("Color", "color", numbersOfColors(gridRef.getColors())));
        builder.addNode("normal", valuesNode("Normal", "vector", numbersOf(gridRef.getNormals())));
        builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", numbersOf2D(gridRef.getTextureCoordinates())));
        builder.addNumbers("height", gridRef.getHeights());
        builder.addBoolean("ccw", gridRef.isCcw());
        builder.addBoolean("colorPerVertex", gridRef.isColorPerVertex());
        builder.addNumber("creaseAngle", gridRef.getCreaseAngle());
        builder.addBoolean("normalPerVertex", gridRef.isNormalPerVertex());
        builder.addBoolean("solid", gridRef.isSolid());
        builder.addValue("xDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, gridRef.getXDimension()));
        builder.addNumber("xSpacing", gridRef.getXSpacing());
        builder.addValue("zDimension", WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFINT32, gridRef.getZDimension()));
        builder.addNumber("zSpacing", gridRef.getZSpacing());
        return builder.build(nodesRef);
    }

    /// BORROW: `geometryRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document.
    private WrlNode extrusionNode(Geometry geometryRef)
    {
        /// BORROW: parameter `geometryRef`; valid in this method.
        ExtrusionSurface extrusionRef = (geometryRef instanceof ExtrusionSurface ? (ExtrusionSurface)(geometryRef) : null);
        ArrayList<Double> orientation = new ArrayList<Double>();
        for ( int i = 0; i < extrusionRef.getOrientationAxes().size(); i++ ) {
            Vector3Dd axis = extrusionRef.getOrientationAxes().get(i);
            orientation.add(axis.x());
            orientation.add(axis.y());
            orientation.add(axis.z());
            orientation.add(extrusionRef.getOrientationAngles().get(i));
        }
        _WrlNodeBuilder builder = new _WrlNodeBuilder("Extrusion", omittingDefaults);
        builder.addBoolean("beginCap", extrusionRef.hasBeginCap());
        builder.addBoolean("ccw", extrusionRef.isCcw());
        builder.addBoolean("convex", extrusionRef.isConvex());
        builder.addNumber("creaseAngle", extrusionRef.getCreaseAngle());
        builder.addNumbers("crossSection", numbersOf2D(extrusionRef.getCrossSection()));
        builder.addBoolean("endCap", extrusionRef.hasEndCap());
        builder.addNumbers("orientation", orientation);
        builder.addNumbers("scale", numbersOf2D(extrusionRef.getScales()));
        builder.addBoolean("solid", extrusionRef.isSolid());
        builder.addNumbers("spine", numbersOf(extrusionRef.getSpine()));
        return builder.build(nodesRef);
    }

    /// BORROW: `inNodesRef`: node list of the `WrlSceneExporter` that holds this object; must
    /// outlive it.
    public _WrlGeometryNodeExporter(boolean inOmittingDefaults, ArrayList<WrlNode> inNodesRef)
    {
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
    /// BORROW: `geometryRef`, `localRef`, `lossesRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be
    /// null.
    public WrlNode exportGeometry(Geometry geometryRef, Matrix4x4d[] localRef, ArrayList<String> lossesRef)
    {
        localRef[0] = new Matrix4x4d();
        /// BORROW: parameter `geometryRef`; valid in this method.
        Sphere sphereRef = (geometryRef instanceof Sphere ? (Sphere)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        Box boxRef = (geometryRef instanceof Box ? (Box)(geometryRef) : null);
        /// BORROW: parameter `geometryRef`; valid in this method.
        Cone coneRef = (geometryRef instanceof Cone ? (Cone)(geometryRef) : null);
        if ( sphereRef != null ) {
            // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
            localRef[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(0, 0, 1)));
            _WrlNodeBuilder builder = new _WrlNodeBuilder("Sphere", omittingDefaults);
            builder.addNumber("radius", sphereRef.getRadius());
            return builder.build(nodesRef);
        }
        if ( boxRef != null ) {
            // A VRML Box is centred on the origin
            localRef[0] = new Matrix4x4d().translation(boxRef.getCenter().multiply(-1.0));
            _WrlNodeBuilder builder = new _WrlNodeBuilder("Box", omittingDefaults);
            builder.addVector("size", boxRef.getSize());
            return builder.build(nodesRef);
        }
        boolean cylinder = coneRef != null && coneRef.getBottomRadius() > 0.0 &&
            coneRef.getTopRadius() == coneRef.getBottomRadius();
        boolean pointed = coneRef != null && coneRef.getBottomRadius() > 0.0 && coneRef.getTopRadius() == 0.0;
        if ( cylinder || pointed ) {
            // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
            localRef[0] = new Matrix4x4d().axisRotation(-Math.PI / 2.0, new Vector3Dd(1, 0, 0))
                .multiply(new Matrix4x4d().translation(0, 0, -coneRef.getHeight() / 2.0));
            _WrlNodeBuilder builder = new _WrlNodeBuilder(cylinder ? "Cylinder" : "Cone", omittingDefaults);
            builder.addNumber(cylinder ? "radius" : "bottomRadius", coneRef.getBottomRadius());
            builder.addNumber("height", coneRef.getHeight());
            builder.addBoolean("side", coneRef.hasSide());
            builder.addBoolean("bottom", coneRef.hasBottom());
            if ( cylinder ) {
                builder.addBoolean("top", coneRef.hasTop());
            }
            return builder.build(nodesRef);
        }
        /// BORROW: result of `_WrlGeometryNodeExporter.meshNode`; valid in this method.
        WrlNode meshRef = meshNode(geometryRef);
        if ( meshRef != null ) {
            return meshRef;
        }
        if ( (geometryRef instanceof ElevationGridSurface ? (ElevationGridSurface)(geometryRef) : null) != null ) {
            return elevationGridNode(geometryRef);
        }
        if ( (geometryRef instanceof ExtrusionSurface ? (ExtrusionSurface)(geometryRef) : null) != null ) {
            return extrusionNode(geometryRef);
        }
        /// BORROW: parameter `geometryRef`; valid in this method.
        PolylineSet linesRef = (geometryRef instanceof PolylineSet ? (PolylineSet)(geometryRef) : null);
        if ( linesRef != null ) {
            return lineSetNode(linesRef.getPoints(), linesRef.getPolylines(), linesRef.getColors(), linesRef.isColorPerVertex());
        }
        /// BORROW: parameter `geometryRef`; valid in this method.
        PointCloud cloudRef = (geometryRef instanceof PointCloud ? (PointCloud)(geometryRef) : null);
        if ( cloudRef != null ) {
            return pointSetNode(cloudRef.getPoints(), cloudRef.getColors());
        }
        /// BORROW: result of `_WrlGeometryNodeExporter.polygonsNode`; valid in this method.
        WrlNode polygonsRef = polygonsNode(geometryRef, new Matrix4x4d());
        lossesRef.add(polygonsRef != null ?
            String.valueOf(coneRef != null ? "a truncated Cone" : "a geometry with no VRML node") +
                " is written as an IndexedFaceSet of its polygons" :
            String.valueOf("a geometry with no VRML node and no polygons is left out"));
        return polygonsRef;
    }

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    /// BORROW: `geometryRef`: valid during the call.
    /// ARENA (return): node of the `nodesRef` list; released with the exported document; may be
    /// null.
    public WrlNode exportPlaced(Geometry geometryRef, Matrix4x4d placement)
    {
        /// BORROW: parameter `geometryRef`; valid in this method.
        PolylineSet linesRef = (geometryRef instanceof PolylineSet ? (PolylineSet)(geometryRef) : null);
        if ( linesRef != null ) {
            return lineSetNode(mapped(linesRef.getPoints(), placement), linesRef.getPolylines(), linesRef.getColors(),
                linesRef.isColorPerVertex());
        }
        /// BORROW: parameter `geometryRef`; valid in this method.
        PointCloud cloudRef = (geometryRef instanceof PointCloud ? (PointCloud)(geometryRef) : null);
        if ( cloudRef != null ) {
            return pointSetNode(mapped(cloudRef.getPoints(), placement), cloudRef.getColors());
        }
        return polygonsNode(geometryRef, placement);
    }
}
