#include <cmath>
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

_WrlGeometryNodeExporter::_WrlGeometryNodeExporter(bool inOmittingDefaults, java::ArrayList<WrlNode *> *inNodesRef):
    omittingDefaults(inOmittingDefaults),
    nodesRef(inNodesRef)
{
}

//= Values ====================================================================

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<Vector3Dd> &vectors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x());
        numbers.add(vectors.get(i).y());
        numbers.add(vectors.get(i).z());
    }
    return numbers;
}

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<Vector2Dd> &vectors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x());
        numbers.add(vectors.get(i).y());
    }
    return numbers;
}

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<ColorRgb> &colors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < colors.size(); i++ ) {
        numbers.add(colors.get(i).r());
        numbers.add(colors.get(i).g());
        numbers.add(colors.get(i).b());
    }
    return numbers;
}

/// Index lists one after the other, each one ended by -1
java::ArrayList<double>
_WrlGeometryNodeExporter::indexesOf(const java::ArrayList<java::ArrayList<int> > &lists)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < lists.size(); i++ ) {
        for ( long j = 0; j < lists.get(i).size(); j++ ) {
            numbers.add(lists.get(i).get(j));
        }
        numbers.add(-1);
    }
    return numbers;
}

java::ArrayList<Vector3Dd>
_WrlGeometryNodeExporter::mapped(const java::ArrayList<Vector3Dd> &points, const Matrix4x4d &map)
{
    java::ArrayList<Vector3Dd> result;
    for ( long i = 0; i < points.size(); i++ ) {
        result.add(map.multiply(points.get(i)));
    }
    return result;
}

//= Nodes =====================================================================

const WrlNode *
_WrlGeometryNodeExporter::valuesNode(const char *typeRef, const char *fieldRef, const java::ArrayList<double> &values)
{
    if ( values.size() == 0 ) {
        return nullptr;
    }
    _WrlNodeBuilder builder(typeRef, omittingDefaults);
    builder.addNumbers(fieldRef, values);
    return builder.build(nodesRef);
}

const WrlNode *
_WrlGeometryNodeExporter::faceSetNode(
    const java::ArrayList<double> &points,
    const java::ArrayList<java::ArrayList<int> > &faces,
    const java::ArrayList<double> &normals,
    const java::ArrayList<double> &colors,
    const java::ArrayList<double> &uvs,
    bool convex,
    bool solid,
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
    const java::ArrayList<Vector3Dd> &points,
    const java::ArrayList<java::ArrayList<int> > &polylines,
    const java::ArrayList<ColorRgb> &colors,
    bool colorPerVertex)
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
_WrlGeometryNodeExporter::pointSetNode(const java::ArrayList<Vector3Dd> &points,
    const java::ArrayList<ColorRgb> &colors)
{
    _WrlNodeBuilder builder("PointSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    return builder.build(nodesRef);
}

/// TriangleMesh, QuadMesh or PolygonMesh; nullptr for any other geometry
const WrlNode *
_WrlGeometryNodeExporter::meshNode(Geometry *geometryRef)
{
    java::ArrayList<double> points;
    java::ArrayList<java::ArrayList<int> > faces;
    java::ArrayList<double> normals;
    java::ArrayList<double> colors;
    java::ArrayList<double> uvs;
    bool convex = true;
    bool solid = true;
    double creaseAngle = 0.0;
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    TriangleMesh *trianglesRef = dynamic_cast<TriangleMesh *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    QuadMesh *quadsRef = dynamic_cast<QuadMesh *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonMesh *polygonsRef = dynamic_cast<PolygonMesh *>(geometryRef);
    if ( trianglesRef != nullptr || quadsRef != nullptr ) {
        int vertexCount = trianglesRef != nullptr ? trianglesRef->getNumVertices() : quadsRef->getNumVertices();
        int corners = trianglesRef != nullptr ? 3 : 4;
        const java::ArrayList<int> &indexes = trianglesRef != nullptr ? trianglesRef->getTriangleIndexesView() :
            quadsRef->getQuadIndices();
        points = trianglesRef != nullptr ? trianglesRef->getVertexPositionsView() : quadsRef->getVertexPositions();
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            java::ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces.add(face);
        }
        java::ArrayList<double> &vertexNormals = trianglesRef != nullptr ? trianglesRef->getVertexNormals() :
            quadsRef->getVertexNormals();
        java::ArrayList<double> &vertexColors = trianglesRef != nullptr ? trianglesRef->getVertexColors() :
            quadsRef->getVertexColors();
        java::ArrayList<double> &vertexUvs = trianglesRef != nullptr ? trianglesRef->getVertexUvs() :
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
    } else if ( polygonsRef != nullptr ) {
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
        return nullptr;
    }
    return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
}

const WrlNode *
_WrlGeometryNodeExporter::elevationGridNode(Geometry *geometryRef)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    ElevationGridSurface *gridRef = dynamic_cast<ElevationGridSurface *>(geometryRef);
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
    ExtrusionSurface *extrusionRef = dynamic_cast<ExtrusionSurface *>(geometryRef);
    java::ArrayList<double> orientation;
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
    java::ArrayList<Vector3Dd> points;
    java::ArrayList<java::ArrayList<int> > faces;
    bool closed = false;
    if ( !polygonsOf(geometryRef, &points, &faces, &closed) ) {
        return nullptr;
    }
    bool reversed = map.determinant() < 0.0;
    bool triangles = true;
    for ( long f = 0; f < faces.size(); f++ ) {
        triangles = triangles && faces.get(f).size() == 3;
        if ( reversed ) {
            java::ArrayList<int> face;
            for ( long k = faces.get(f).size() - 1; k >= 0; k-- ) {
                face.add(faces.get(f).get(k));
            }
            faces.set(f, face);
        }
    }
    return faceSetNode(numbersOf(mapped(points, map)), faces, java::ArrayList<double>(),
        java::ArrayList<double>(), java::ArrayList<double>(), triangles, closed, 0.0);
}

//= Polygons ==================================================================

/**
The polygons of a geometry, counterclockwise seen from outside: those of
a mesh, else of its boundary representation, else its triangles.
@param closedRef true for the boundary of a volume
@return false when it has none
*/
bool
_WrlGeometryNodeExporter::polygonsOf(Geometry *geometryRef, java::ArrayList<Vector3Dd> *pointsRef,
    java::ArrayList<java::ArrayList<int> > *facesRef, bool *closedRef)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    TriangleMesh *trianglesRef = dynamic_cast<TriangleMesh *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    QuadMesh *quadsRef = dynamic_cast<QuadMesh *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonMesh *polygonsRef = dynamic_cast<PolygonMesh *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolygonalSurface *surfaceRef = dynamic_cast<PolygonalSurface *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Volume *volumeRef = dynamic_cast<Volume *>(geometryRef);
    *closedRef = volumeRef != nullptr;
    if ( trianglesRef != nullptr || quadsRef != nullptr ) {
        const java::ArrayList<double> &positions = trianglesRef != nullptr ? trianglesRef->getVertexPositionsView() :
            quadsRef->getVertexPositions();
        int corners = trianglesRef != nullptr ? 3 : 4;
        const java::ArrayList<int> &indexes = trianglesRef != nullptr ? trianglesRef->getTriangleIndexesView() :
            quadsRef->getQuadIndices();
        for ( long i = 0; i + 2 < positions.size(); i += 3 ) {
            pointsRef->add(Vector3Dd(positions.get(i), positions.get(i + 1), positions.get(i + 2)));
        }
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            java::ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            facesRef->add(face);
        }
    } else if ( polygonsRef != nullptr ) {
        for ( int v = 0; v < polygonsRef->getVertexCount(); v++ ) {
            pointsRef->add(polygonsRef->getPosition(v));
        }
        for ( int f = 0; f < polygonsRef->getFaceCount(); f++ ) {
            facesRef->add(polygonsRef->getFace(f));
        }
    } else if ( surfaceRef != nullptr || volumeRef != nullptr ) {
        /// BORROW: parameter `geometryRef`, null for other geometries; never deleted here.
        PolyhedralBoundedSolid *brepRef = dynamic_cast<PolyhedralBoundedSolid *>(geometryRef);
        if ( brepRef != nullptr ) {
            addBrepPolygons(brepRef, pointsRef, facesRef);
        } else {
            /// OWN: deleted in this function; may be null.
            PolyhedralBoundedSolid *solid = surfaceRef != nullptr ? surfaceRef->exportToPolyhedralBoundedSolid() :
                volumeRef->exportToPolyhedralBoundedSolid();
            if ( solid != nullptr ) {
                addBrepPolygons(solid, pointsRef, facesRef);
            }
            delete solid;
        }
    } else {
        TriangleMeshGroup group;
        if ( GeometryTriangulator::exportToTriangleMeshGroup(geometryRef, group) ) {
            for ( long m = 0; m < group.getMeshes().size(); m++ ) {
                java::ArrayList<java::ArrayList<int> > meshFaces;
                java::ArrayList<Vector3Dd> meshPoints;
                bool meshClosed = false;
                polygonsOf(&group.getMeshes().get(m), &meshPoints, &meshFaces, &meshClosed);
                int offset = (int)pointsRef->size();
                pointsRef->addAll(meshPoints);
                for ( long f = 0; f < meshFaces.size(); f++ ) {
                    java::ArrayList<int> face;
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
_WrlGeometryNodeExporter::indexOf(const _PolyhedralBoundedSolidVertex *vertexRef, java::ArrayList<Vector3Dd> *pointsRef,
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const int *knownRef = indexesRef->get(vertexRef);
    if ( knownRef != nullptr ) {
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
_WrlGeometryNodeExporter::addBrepPolygons(PolyhedralBoundedSolid *solidRef, java::ArrayList<Vector3Dd> *pointsRef,
    java::ArrayList<java::ArrayList<int> > *facesRef)
{
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> indexes;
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
        java::ArrayList<int> polygon;
        do {
            if ( currentRef == nullptr || currentRef->getStartingVertex() == nullptr ) {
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
_WrlGeometryNodeExporter::addTriangulatedFace(_PolyhedralBoundedSolidFace *faceRef, java::ArrayList<Vector3Dd> *pointsRef,
    java::ArrayList<java::ArrayList<int> > *facesRef,
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexesRef)
{
    // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
    Vector3Dd n = faceRef->containingPlaneNormal().normalized();
    Vector3Dd reference = std::fabs(n.x()) <= std::fabs(n.y()) && std::fabs(n.x()) <= std::fabs(n.z()) ?
        Vector3Dd(1, 0, 0) : (std::fabs(n.y()) <= std::fabs(n.z()) ? Vector3Dd(0, 1, 0) : Vector3Dd(0, 0, 1));
    Vector3Dd u = reference.crossProduct(n).normalized();
    Vector3Dd v = n.crossProduct(u);
    Vector3Dd origin = faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();

    Polygon2D polygon;
    java::ArrayList<int> ids;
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
            if ( currentRef == nullptr || currentRef->getStartingVertex() == nullptr ) {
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
        java::ArrayList<int> triangle;
        for ( int corner = 0; corner < 3; corner++ ) {
            triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
        }
        facesRef->add(triangle);
    }
}

//= Geometry ==================================================================

const WrlNode *
_WrlGeometryNodeExporter::exportGeometry(Geometry *geometryRef, Matrix4x4d *localRef,
    java::ArrayList<java::String> *lossesRef)
{
    *localRef = Matrix4x4d();
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Sphere *sphereRef = dynamic_cast<Sphere *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Box *boxRef = dynamic_cast<Box *>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    Cone *coneRef = dynamic_cast<Cone *>(geometryRef);
    if ( sphereRef != nullptr ) {
        // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
        *localRef = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1)));
        _WrlNodeBuilder builder("Sphere", omittingDefaults);
        builder.addNumber("radius", sphereRef->getRadius());
        return builder.build(nodesRef);
    }
    if ( boxRef != nullptr ) {
        // A VRML Box is centred on the origin
        *localRef = Matrix4x4d().translation(boxRef->getCenter().multiply(-1.0));
        _WrlNodeBuilder builder("Box", omittingDefaults);
        builder.addVector("size", boxRef->getSize());
        return builder.build(nodesRef);
    }
    bool cylinder = coneRef != nullptr && coneRef->getBottomRadius() > 0.0 &&
        coneRef->getTopRadius() == coneRef->getBottomRadius();
    bool pointed = coneRef != nullptr && coneRef->getBottomRadius() > 0.0 && coneRef->getTopRadius() == 0.0;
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
    if ( meshRef != nullptr ) {
        return meshRef;
    }
    if ( dynamic_cast<ElevationGridSurface *>(geometryRef) != nullptr ) {
        return elevationGridNode(geometryRef);
    }
    if ( dynamic_cast<ExtrusionSurface *>(geometryRef) != nullptr ) {
        return extrusionNode(geometryRef);
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolylineSet *linesRef = dynamic_cast<PolylineSet *>(geometryRef);
    if ( linesRef != nullptr ) {
        return lineSetNode(linesRef->getPoints(), linesRef->getPolylines(), linesRef->getColors(), linesRef->isColorPerVertex());
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PointCloud *cloudRef = dynamic_cast<PointCloud *>(geometryRef);
    if ( cloudRef != nullptr ) {
        return pointSetNode(cloudRef->getPoints(), cloudRef->getColors());
    }
    /// BORROW: result of `_WrlGeometryNodeExporter::polygonsNode`; valid in this function; never
    /// deleted here.
    const WrlNode *polygonsRef = polygonsNode(geometryRef, Matrix4x4d());
    lossesRef->add(polygonsRef != nullptr ?
        java::String(coneRef != nullptr ? "a truncated Cone" : "a geometry with no VRML node") +
            " is written as an IndexedFaceSet of its polygons" :
        java::String("a geometry with no VRML node and no polygons is left out"));
    return polygonsRef;
}

const WrlNode *
_WrlGeometryNodeExporter::exportPlaced(Geometry *geometryRef, const Matrix4x4d &placement)
{
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PolylineSet *linesRef = dynamic_cast<PolylineSet *>(geometryRef);
    if ( linesRef != nullptr ) {
        return lineSetNode(mapped(linesRef->getPoints(), placement), linesRef->getPolylines(), linesRef->getColors(),
            linesRef->isColorPerVertex());
    }
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    PointCloud *cloudRef = dynamic_cast<PointCloud *>(geometryRef);
    if ( cloudRef != nullptr ) {
        return pointSetNode(mapped(cloudRef->getPoints(), placement), cloudRef->getColors());
    }
    return polygonsNode(geometryRef, placement);
}
