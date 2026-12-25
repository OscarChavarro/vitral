#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"

_WrlGeometryNodeExporter::_WrlGeometryNodeExporter(BOOLEAN inOmittingDefaults, ArrayList<WrlNode *> *inNodesRef):
    omittingDefaults(inOmittingDefaults),
    nodesRef(inNodesRef)
{
}

//= Values ====================================================================

ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const ArrayList<Vector3Dd> &vectors)
{
    ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x());
        numbers.add(vectors.get(i).y());
        numbers.add(vectors.get(i).z());
    }
    return numbers;
}

ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const ArrayList<Vector2Dd> &vectors)
{
    ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x());
        numbers.add(vectors.get(i).y());
    }
    return numbers;
}

ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const ArrayList<ColorRgb> &colors)
{
    ArrayList<double> numbers;
    for ( long i = 0; i < colors.size(); i++ ) {
        numbers.add(colors.get(i).r());
        numbers.add(colors.get(i).g());
        numbers.add(colors.get(i).b());
    }
    return numbers;
}

/// Index lists one after the other, each one ended by -1
ArrayList<double>
_WrlGeometryNodeExporter::indexesOf(const ArrayList<ArrayList<int> > &lists)
{
    ArrayList<double> numbers;
    for ( long i = 0; i < lists.size(); i++ ) {
        for ( long j = 0; j < lists.get(i).size(); j++ ) {
            numbers.add(lists.get(i).get(j));
        }
        numbers.add(-1);
    }
    return numbers;
}

ArrayList<Vector3Dd>
_WrlGeometryNodeExporter::mapped(const ArrayList<Vector3Dd> &points, const Matrix4x4d &map)
{
    ArrayList<Vector3Dd> result;
    for ( long i = 0; i < points.size(); i++ ) {
        result.add(map.multiply(points.get(i)));
    }
    return result;
}

//= Nodes =====================================================================

const WrlNode *
_WrlGeometryNodeExporter::valuesNode(const char *typeRef, const char *fieldRef, const ArrayList<double> &values)
{
    if ( values.size() == 0 ) {
        return NULL;
    }
    _WrlNodeBuilder builder(typeRef, omittingDefaults);
    builder.addNumbers(fieldRef, values);
    return builder.build(nodesRef);
}

const WrlNode *
_WrlGeometryNodeExporter::faceSetNode(
    const ArrayList<double> &points,
    const ArrayList<ArrayList<int> > &faces,
    const ArrayList<double> &normals,
    const ArrayList<double> &colors,
    const ArrayList<double> &uvs,
    BOOLEAN convex,
    BOOLEAN solid,
    double creaseAngle)
{
    // Normals, colors and texture coordinates per vertex, indexed as the points (6.23)
    _WrlNodeBuilder builder("IndexedFaceSet", omittingDefaults);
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

const WrlNode *
_WrlGeometryNodeExporter::lineSetNode(
    const ArrayList<Vector3Dd> &points,
    const ArrayList<ArrayList<int> > &polylines,
    const ArrayList<ColorRgb> &colors,
    BOOLEAN colorPerVertex)
{
    // Colors per point, or per polyline, without colorIndex (6.24)
    _WrlNodeBuilder builder("IndexedLineSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNumbers("coordIndex", indexesOf(polylines));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    builder.addBoolean("colorPerVertex", colorPerVertex);
    return builder.build(nodesRef);
}

const WrlNode *
_WrlGeometryNodeExporter::pointSetNode(const ArrayList<Vector3Dd> &points,
    const ArrayList<ColorRgb> &colors)
{
    _WrlNodeBuilder builder("PointSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    return builder.build(nodesRef);
}

/// TriangleMesh, QuadMesh or PolygonMesh; NULL for any other geometry
const WrlNode *
_WrlGeometryNodeExporter::meshNode(Geometry *geometryRef)
{
    ArrayList<double> points;
    ArrayList<ArrayList<int> > faces;
    ArrayList<double> normals;
    ArrayList<double> colors;
    ArrayList<double> uvs;
    BOOLEAN convex = TRUE;
    BOOLEAN solid = TRUE;
    double creaseAngle = 0.0;
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    TriangleMesh *trianglesRef = (geometryRef != NULL && geometryRef->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)geometryRef : (TriangleMesh *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    QuadMesh *quadsRef = (geometryRef != NULL && geometryRef->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)geometryRef : (QuadMesh *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonMesh *polygonsRef = (geometryRef != NULL && geometryRef->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)geometryRef : (PolygonMesh *)NULL);
    if ( trianglesRef != NULL || quadsRef != NULL ) {
        int vertexCount = trianglesRef != NULL ? trianglesRef->getNumVertices() : quadsRef->getNumVertices();
        int corners = trianglesRef != NULL ? 3 : 4;
        const ArrayList<int> &indexes = trianglesRef != NULL ? trianglesRef->getTriangleIndexesView() :
            quadsRef->getQuadIndices();
        points = trianglesRef != NULL ? trianglesRef->getVertexPositionsView() : quadsRef->getVertexPositions();
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces.add(face);
        }
        ArrayList<double> &vertexNormals = trianglesRef != NULL ? trianglesRef->getVertexNormals() :
            quadsRef->getVertexNormals();
        ArrayList<double> &vertexColors = trianglesRef != NULL ? trianglesRef->getVertexColors() :
            quadsRef->getVertexColors();
        ArrayList<double> &vertexUvs = trianglesRef != NULL ? trianglesRef->getVertexUvs() :
            quadsRef->getVertexUvs();
        if ( vertexNormals.size() == 3L * vertexCount ) {
            normals = vertexNormals;
        }
        if ( vertexColors.size() == 3L * vertexCount ) {
            colors = vertexColors;
        }
        if ( vertexUvs.size() == 2L * vertexCount ) {
            uvs = vertexUvs;
        }
    } else if ( polygonsRef != NULL ) {
        for ( int v = 0; v < polygonsRef->getVertexCount(); v++ ) {
            Vector3Dd p = polygonsRef->getPosition(v);
            points.add(p.x());
            points.add(p.y());
            points.add(p.z());
            if ( polygonsRef->hasNormals() ) {
                Vector3Dd n = polygonsRef->getNormal(v);
                normals.add(n.x());
                normals.add(n.y());
                normals.add(n.z());
            }
            if ( polygonsRef->hasColors() ) {
                ColorRgb c = polygonsRef->getColor(v);
                colors.add(c.r());
                colors.add(c.g());
                colors.add(c.b());
            }
            if ( polygonsRef->hasUvs() ) {
                Vector2Dd t = polygonsRef->getUv(v);
                uvs.add(t.x());
                uvs.add(t.y());
            }
        }
        for ( int f = 0; f < polygonsRef->getFaceCount(); f++ ) {
            faces.add(polygonsRef->getFace(f));
        }
        convex = polygonsRef->isConvex();
        solid = polygonsRef->isSolid();
        creaseAngle = polygonsRef->getCreaseAngle();
    } else {
        return NULL;
    }
    return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
}

const WrlNode *
_WrlGeometryNodeExporter::elevationGridNode(Geometry *geometryRef)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    ElevationGridSurface *gridRef = (geometryRef != NULL && geometryRef->instanceOf(ElevationGridSurface::CLASS) ? (ElevationGridSurface *)geometryRef : (ElevationGridSurface *)NULL);
    _WrlNodeBuilder builder("ElevationGrid", omittingDefaults);
    builder.addNode("color", valuesNode("Color", "color", numbersOf(gridRef->getColors())));
    builder.addNode("normal", valuesNode("Normal", "vector", numbersOf(gridRef->getNormals())));
    builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", numbersOf(gridRef->getTextureCoordinates())));
    builder.addNumbers("height", gridRef->getHeights());
    builder.addBoolean("ccw", gridRef->isCcw());
    builder.addBoolean("colorPerVertex", gridRef->isColorPerVertex());
    builder.addNumber("creaseAngle", gridRef->getCreaseAngle());
    builder.addBoolean("normalPerVertex", gridRef->isNormalPerVertex());
    builder.addBoolean("solid", gridRef->isSolid());
    builder.addValue("xDimension", WrlFieldValue::ofNumber(WRL_SFINT32, gridRef->getXDimension()));
    builder.addNumber("xSpacing", gridRef->getXSpacing());
    builder.addValue("zDimension", WrlFieldValue::ofNumber(WRL_SFINT32, gridRef->getZDimension()));
    builder.addNumber("zSpacing", gridRef->getZSpacing());
    return builder.build(nodesRef);
}

const WrlNode *
_WrlGeometryNodeExporter::extrusionNode(Geometry *geometryRef)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    ExtrusionSurface *extrusionRef = (geometryRef != NULL && geometryRef->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)geometryRef : (ExtrusionSurface *)NULL);
    ArrayList<double> orientation;
    for ( long i = 0; i < extrusionRef->getOrientationAxes().size(); i++ ) {
        const Vector3Dd &axis = extrusionRef->getOrientationAxes().get(i);
        orientation.add(axis.x());
        orientation.add(axis.y());
        orientation.add(axis.z());
        orientation.add(extrusionRef->getOrientationAngles().get(i));
    }
    _WrlNodeBuilder builder("Extrusion", omittingDefaults);
    builder.addBoolean("beginCap", extrusionRef->hasBeginCap());
    builder.addBoolean("ccw", extrusionRef->isCcw());
    builder.addBoolean("convex", extrusionRef->isConvex());
    builder.addNumber("creaseAngle", extrusionRef->getCreaseAngle());
    builder.addNumbers("crossSection", numbersOf(extrusionRef->getCrossSection()));
    builder.addBoolean("endCap", extrusionRef->hasEndCap());
    builder.addNumbers("orientation", orientation);
    builder.addNumbers("scale", numbersOf(extrusionRef->getScales()));
    builder.addBoolean("solid", extrusionRef->isSolid());
    builder.addNumbers("spine", numbersOf(extrusionRef->getSpine()));
    return builder.build(nodesRef);
}

/// The polygons of the geometry through the map, without attributes; a reflection reverses them
const WrlNode *
_WrlGeometryNodeExporter::polygonsNode(Geometry *geometryRef, const Matrix4x4d &map)
{
    ArrayList<Vector3Dd> points;
    ArrayList<ArrayList<int> > faces;
    BOOLEAN closed = FALSE;
    if ( !polygonsOf(geometryRef, &points, &faces, &closed) ) {
        return NULL;
    }
    BOOLEAN reversed = map.determinant() < 0.0;
    BOOLEAN triangles = TRUE;
    for ( long f = 0; f < faces.size(); f++ ) {
        triangles = triangles && faces.get(f).size() == 3;
        if ( reversed ) {
            ArrayList<int> face;
            for ( long k = faces.get(f).size() - 1; k >= 0; k-- ) {
                face.add(faces.get(f).get(k));
            }
            faces.set(f, face);
        }
    }
    return faceSetNode(numbersOf(mapped(points, map)), faces, ArrayList<double>(),
        ArrayList<double>(), ArrayList<double>(), triangles, closed, 0.0);
}

//= Polygons ==================================================================

/**
The polygons of a geometry, counterclockwise seen from outside: those of
a mesh, else of its boundary representation, else its triangles.
@param closedRef true for the boundary of a volume
@return false when it has none
*/
BOOLEAN
_WrlGeometryNodeExporter::polygonsOf(Geometry *geometryRef, ArrayList<Vector3Dd> *pointsRef,
    ArrayList<ArrayList<int> > *facesRef, BOOLEAN *closedRef)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    TriangleMesh *trianglesRef = (geometryRef != NULL && geometryRef->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)geometryRef : (TriangleMesh *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    QuadMesh *quadsRef = (geometryRef != NULL && geometryRef->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)geometryRef : (QuadMesh *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonMesh *polygonsRef = (geometryRef != NULL && geometryRef->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)geometryRef : (PolygonMesh *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonalSurface *surfaceRef = (geometryRef != NULL && geometryRef->instanceOf(PolygonalSurface::CLASS) ? (PolygonalSurface *)geometryRef : (PolygonalSurface *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Volume *volumeRef = (geometryRef != NULL && geometryRef->instanceOf(Volume::CLASS) ? (Volume *)geometryRef : (Volume *)NULL);
    *closedRef = volumeRef != NULL;
    if ( trianglesRef != NULL || quadsRef != NULL ) {
        const ArrayList<double> &positions = trianglesRef != NULL ? trianglesRef->getVertexPositionsView() :
            quadsRef->getVertexPositions();
        int corners = trianglesRef != NULL ? 3 : 4;
        const ArrayList<int> &indexes = trianglesRef != NULL ? trianglesRef->getTriangleIndexesView() :
            quadsRef->getQuadIndices();
        long i;
        for ( i = 0; i + 2 < positions.size(); i += 3 ) {
            pointsRef->add(Vector3Dd(positions.get(i), positions.get(i + 1), positions.get(i + 2)));
        }
        for ( i = 0; i + corners <= indexes.size(); i += corners ) {
            ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            facesRef->add(face);
        }
    } else if ( polygonsRef != NULL ) {
        for ( int v = 0; v < polygonsRef->getVertexCount(); v++ ) {
            pointsRef->add(polygonsRef->getPosition(v));
        }
        for ( int f = 0; f < polygonsRef->getFaceCount(); f++ ) {
            facesRef->add(polygonsRef->getFace(f));
        }
    } else if ( surfaceRef != NULL || volumeRef != NULL ) {
        /// BORROW: parameter `geometryRef`, null for other geometries; never deleted here.
        PolyhedralBoundedSolid *brepRef = geometryRef->instanceOf(PolyhedralBoundedSolid::CLASS) ?
            (PolyhedralBoundedSolid *)geometryRef : (PolyhedralBoundedSolid *)NULL;
        if ( brepRef != NULL ) {
            addBrepPolygons(brepRef, pointsRef, facesRef);
        } else {
            /// OWN: deleted in this function; may be null.
            PolyhedralBoundedSolid *solid = surfaceRef != NULL ? surfaceRef->exportToPolyhedralBoundedSolid() :
                volumeRef->exportToPolyhedralBoundedSolid();
            if ( solid != NULL ) {
                addBrepPolygons(solid, pointsRef, facesRef);
            }
            delete solid;
        }
    } else {
        TriangleMeshGroup group;
        if ( GeometryTriangulator::exportToTriangleMeshGroup(geometryRef, group) ) {
            for ( long m = 0; m < group.getMeshes().size(); m++ ) {
                ArrayList<ArrayList<int> > meshFaces;
                ArrayList<Vector3Dd> meshPoints;
                BOOLEAN meshClosed = FALSE;
                polygonsOf(&group.getMeshes().get(m), &meshPoints, &meshFaces, &meshClosed);
                int offset = (int)pointsRef->size();
                pointsRef->addAll(meshPoints);
                for ( long f = 0; f < meshFaces.size(); f++ ) {
                    ArrayList<int> face;
                    for ( long k = 0; k < meshFaces.get(f).size(); k++ ) {
                        face.add(offset + meshFaces.get(f).get(k));
                    }
                    facesRef->add(face);
                }
            }
        }
    }
    return facesRef->size() > 0;
}

int
_WrlGeometryNodeExporter::indexOf(const _PolyhedralBoundedSolidVertex *vertexRef, ArrayList<Vector3Dd> *pointsRef,
    HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const int *knownRef = indexesRef->get(vertexRef);
    if ( knownRef != NULL ) {
        return *knownRef;
    }
    int index = (int)pointsRef->size();
    pointsRef->add(vertexRef->getPosition());
    indexesRef->put(vertexRef, index);
    return index;
}

/**
One polygon per face with one loop. A face with holes is triangulated in
its plane, since an IndexedFaceSet has no holes. Faces without area (the
wires and points of curves) are left out.
*/
void
_WrlGeometryNodeExporter::addBrepPolygons(PolyhedralBoundedSolid *solidRef, ArrayList<Vector3Dd> *pointsRef,
    ArrayList<ArrayList<int> > *facesRef)
{
    HashMap<const _PolyhedralBoundedSolidVertex *, int> indexes;
    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace *faceRef = solidRef->getPolygonsList().get(i);
        if ( faceRef->getBoundariesList().size() == 0 || !faceRef->hasContainingPlane() ) {
            continue;
        }
        if ( faceRef->getBoundariesList().size() > 1 ) {
            addTriangulatedFace(faceRef, pointsRef, facesRef, &indexes);
            continue;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge *startRef = faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge *currentRef = startRef;
        ArrayList<int> polygon;
        do {
            if ( currentRef == NULL || currentRef->getStartingVertex() == NULL ) {
                polygon.clear();
                break;
            }
            polygon.add(indexOf(currentRef->getStartingVertex(), pointsRef, &indexes));
            currentRef = currentRef->next();
        } while ( currentRef != startRef );
        if ( polygon.size() >= 3 ) {
            facesRef->add(polygon);
        }
    }
}

void
_WrlGeometryNodeExporter::addTriangulatedFace(_PolyhedralBoundedSolidFace *faceRef, ArrayList<Vector3Dd> *pointsRef,
    ArrayList<ArrayList<int> > *facesRef,
    HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef)
{
    // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
    Vector3Dd n = faceRef->containingPlaneNormal().normalized();
    Vector3Dd reference = fabs(n.x()) <= fabs(n.y()) && fabs(n.x()) <= fabs(n.z()) ?
        Vector3Dd(1, 0, 0) : (fabs(n.y()) <= fabs(n.z()) ? Vector3Dd(0, 1, 0) : Vector3Dd(0, 0, 1));
    Vector3Dd u = reference.crossProduct(n).normalized();
    Vector3Dd v = n.crossProduct(u);
    Vector3Dd origin = faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();

    Polygon2D polygon;
    ArrayList<int> ids;
    for ( long l = 0; l < faceRef->getBoundariesList().size(); l++ ) {
        if ( l > 0 ) {
            polygon.nextLoop();
        }
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge *startRef = faceRef->getBoundariesList().get(l)->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge *currentRef = startRef;
        do {
            if ( currentRef == NULL || currentRef->getStartingVertex() == NULL ) {
                return;
            }
            Vector3Dd d = currentRef->getStartingVertex()->getPosition().subtract(origin);
            polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
            ids.add(indexOf(currentRef->getStartingVertex(), pointsRef, indexesRef));
            currentRef = currentRef->next();
        } while ( currentRef != startRef );
    }
    MonotoneDecompositionTriangulator triangulator;
    PolygonTriangulation triangulation = triangulator.triangulate(polygon);
    for ( long k = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++ ) {
        const Vector2Dd &added = triangulation.getVertex(k);
        ids.add((int)pointsRef->size());
        pointsRef->add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
    }
    for ( long t = 0; t < triangulation.getTriangleCount(); t++ ) {
        ArrayList<int> triangle;
        for ( int corner = 0; corner < 3; corner++ ) {
            triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
        }
        facesRef->add(triangle);
    }
}

//= Geometry ==================================================================

const WrlNode *
_WrlGeometryNodeExporter::exportGeometry(Geometry *geometryRef, Matrix4x4d *localRef,
    ArrayList<String> *lossesRef)
{
    *localRef = Matrix4x4d();
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Sphere *sphereRef = (geometryRef != NULL && geometryRef->instanceOf(Sphere::CLASS) ? (Sphere *)geometryRef : (Sphere *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Box *boxRef = (geometryRef != NULL && geometryRef->instanceOf(Box::CLASS) ? (Box *)geometryRef : (Box *)NULL);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Cone *coneRef = (geometryRef != NULL && geometryRef->instanceOf(Cone::CLASS) ? (Cone *)geometryRef : (Cone *)NULL);
    if ( sphereRef != NULL ) {
        // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
        *localRef = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1)));
        _WrlNodeBuilder builder("Sphere", omittingDefaults);
        builder.addNumber("radius", sphereRef->getRadius());
        return builder.build(nodesRef);
    }
    if ( boxRef != NULL ) {
        // A VRML Box is centred on the origin
        *localRef = Matrix4x4d().translation(boxRef->getCenter().multiply(-1.0));
        _WrlNodeBuilder builder("Box", omittingDefaults);
        builder.addVector("size", boxRef->getSize());
        return builder.build(nodesRef);
    }
    BOOLEAN cylinder = coneRef != NULL && coneRef->getBottomRadius() > 0.0 &&
        coneRef->getTopRadius() == coneRef->getBottomRadius();
    BOOLEAN pointed = coneRef != NULL && coneRef->getBottomRadius() > 0.0 && coneRef->getTopRadius() == 0.0;
    if ( cylinder || pointed ) {
        // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
        *localRef = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().translation(0, 0, -coneRef->getHeight() / 2.0));
        _WrlNodeBuilder builder(cylinder ? "Cylinder" : "Cone", omittingDefaults);
        builder.addNumber(cylinder ? "radius" : "bottomRadius", coneRef->getBottomRadius());
        builder.addNumber("height", coneRef->getHeight());
        builder.addBoolean("side", coneRef->hasSide());
        builder.addBoolean("bottom", coneRef->hasBottom());
        if ( cylinder ) {
            builder.addBoolean("top", coneRef->hasTop());
        }
        return builder.build(nodesRef);
    }
    /// BORROW: result of `_WrlGeometryNodeExporter::meshNode`; valid in this function; never
    /// deleted here.
    const WrlNode *meshRef = meshNode(geometryRef);
    if ( meshRef != NULL ) {
        return meshRef;
    }
    if ( (geometryRef != NULL && geometryRef->instanceOf(ElevationGridSurface::CLASS)) ) {
        return elevationGridNode(geometryRef);
    }
    if ( (geometryRef != NULL && geometryRef->instanceOf(ExtrusionSurface::CLASS)) ) {
        return extrusionNode(geometryRef);
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolylineSet *linesRef = (geometryRef != NULL && geometryRef->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)geometryRef : (PolylineSet *)NULL);
    if ( linesRef != NULL ) {
        return lineSetNode(linesRef->getPoints(), linesRef->getPolylines(), linesRef->getColors(), linesRef->isColorPerVertex());
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PointCloud *cloudRef = (geometryRef != NULL && geometryRef->instanceOf(PointCloud::CLASS) ? (PointCloud *)geometryRef : (PointCloud *)NULL);
    if ( cloudRef != NULL ) {
        return pointSetNode(cloudRef->getPoints(), cloudRef->getColors());
    }
    /// BORROW: result of `_WrlGeometryNodeExporter::polygonsNode`; valid in this function; never
    /// deleted here.
    const WrlNode *polygonsRef = polygonsNode(geometryRef, Matrix4x4d());
    lossesRef->add(polygonsRef != NULL ?
        String(coneRef != NULL ? "a truncated Cone" : "a geometry with no VRML node") +
            " is written as an IndexedFaceSet of its polygons" :
        String("a geometry with no VRML node and no polygons is left out"));
    return polygonsRef;
}

const WrlNode *
_WrlGeometryNodeExporter::exportPlaced(Geometry *geometryRef, const Matrix4x4d &placement)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolylineSet *linesRef = (geometryRef != NULL && geometryRef->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)geometryRef : (PolylineSet *)NULL);
    if ( linesRef != NULL ) {
        return lineSetNode(mapped(linesRef->getPoints(), placement), linesRef->getPolylines(), linesRef->getColors(),
            linesRef->isColorPerVertex());
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PointCloud *cloudRef = (geometryRef != NULL && geometryRef->instanceOf(PointCloud::CLASS) ? (PointCloud *)geometryRef : (PointCloud *)NULL);
    if ( cloudRef != NULL ) {
        return pointSetNode(mapped(cloudRef->getPoints(), placement), cloudRef->getColors());
    }
    return polygonsNode(geometryRef, placement);
}
