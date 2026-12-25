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

_WrlGeometryNodeExporter::_WrlGeometryNodeExporter(BOOLEAN inOmittingDefaults, ArrayList<WrlNode *> *inNodes):
    omittingDefaults(inOmittingDefaults),
    nodes(inNodes)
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
_WrlGeometryNodeExporter::valuesNode(const char *type, const char *field, const ArrayList<double> &values)
{
    if ( values.size() == 0 ) {
        return NULL;
    }
    _WrlNodeBuilder builder(type, omittingDefaults);
    builder.addNumbers(field, values);
    return builder.build(nodes);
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
    return builder.build(nodes);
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
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::pointSetNode(const ArrayList<Vector3Dd> &points,
    const ArrayList<ColorRgb> &colors)
{
    _WrlNodeBuilder builder("PointSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    return builder.build(nodes);
}

/// TriangleMesh, QuadMesh or PolygonMesh; nullptr for any other geometry
const WrlNode *
_WrlGeometryNodeExporter::meshNode(Geometry *geometry)
{
    ArrayList<double> points;
    ArrayList<ArrayList<int> > faces;
    ArrayList<double> normals;
    ArrayList<double> colors;
    ArrayList<double> uvs;
    BOOLEAN convex = TRUE;
    BOOLEAN solid = TRUE;
    double creaseAngle = 0.0;
    TriangleMesh *triangles = (geometry != NULL && geometry->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)geometry : (TriangleMesh *)NULL);
    QuadMesh *quads = (geometry != NULL && geometry->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)geometry : (QuadMesh *)NULL);
    PolygonMesh *polygons = (geometry != NULL && geometry->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)geometry : (PolygonMesh *)NULL);
    if ( triangles != NULL || quads != NULL ) {
        int vertexCount = triangles != NULL ? triangles->getNumVertices() : quads->getNumVertices();
        int corners = triangles != NULL ? 3 : 4;
        const ArrayList<int> &indexes = triangles != NULL ? triangles->getTriangleIndexesView() :
            quads->getQuadIndices();
        points = triangles != NULL ? triangles->getVertexPositionsView() : quads->getVertexPositions();
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces.add(face);
        }
        ArrayList<double> &vertexNormals = triangles != NULL ? triangles->getVertexNormals() :
            quads->getVertexNormals();
        ArrayList<double> &vertexColors = triangles != NULL ? triangles->getVertexColors() :
            quads->getVertexColors();
        ArrayList<double> &vertexUvs = triangles != NULL ? triangles->getVertexUvs() :
            quads->getVertexUvs();
        if ( vertexNormals.size() == 3L * vertexCount ) {
            normals = vertexNormals;
        }
        if ( vertexColors.size() == 3L * vertexCount ) {
            colors = vertexColors;
        }
        if ( vertexUvs.size() == 2L * vertexCount ) {
            uvs = vertexUvs;
        }
    } else if ( polygons != NULL ) {
        for ( int v = 0; v < polygons->getVertexCount(); v++ ) {
            Vector3Dd p = polygons->getPosition(v);
            points.add(p.x());
            points.add(p.y());
            points.add(p.z());
            if ( polygons->hasNormals() ) {
                Vector3Dd n = polygons->getNormal(v);
                normals.add(n.x());
                normals.add(n.y());
                normals.add(n.z());
            }
            if ( polygons->hasColors() ) {
                ColorRgb c = polygons->getColor(v);
                colors.add(c.r());
                colors.add(c.g());
                colors.add(c.b());
            }
            if ( polygons->hasUvs() ) {
                Vector2Dd t = polygons->getUv(v);
                uvs.add(t.x());
                uvs.add(t.y());
            }
        }
        for ( int f = 0; f < polygons->getFaceCount(); f++ ) {
            faces.add(polygons->getFace(f));
        }
        convex = polygons->isConvex();
        solid = polygons->isSolid();
        creaseAngle = polygons->getCreaseAngle();
    } else {
        return NULL;
    }
    return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
}

const WrlNode *
_WrlGeometryNodeExporter::elevationGridNode(Geometry *geometry)
{
    ElevationGridSurface *grid = (geometry != NULL && geometry->instanceOf(ElevationGridSurface::CLASS) ? (ElevationGridSurface *)geometry : (ElevationGridSurface *)NULL);
    _WrlNodeBuilder builder("ElevationGrid", omittingDefaults);
    builder.addNode("color", valuesNode("Color", "color", numbersOf(grid->getColors())));
    builder.addNode("normal", valuesNode("Normal", "vector", numbersOf(grid->getNormals())));
    builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", numbersOf(grid->getTextureCoordinates())));
    builder.addNumbers("height", grid->getHeights());
    builder.addBoolean("ccw", grid->isCcw());
    builder.addBoolean("colorPerVertex", grid->isColorPerVertex());
    builder.addNumber("creaseAngle", grid->getCreaseAngle());
    builder.addBoolean("normalPerVertex", grid->isNormalPerVertex());
    builder.addBoolean("solid", grid->isSolid());
    builder.addValue("xDimension", WrlFieldValue::ofNumber(WRL_SFINT32, grid->getXDimension()));
    builder.addNumber("xSpacing", grid->getXSpacing());
    builder.addValue("zDimension", WrlFieldValue::ofNumber(WRL_SFINT32, grid->getZDimension()));
    builder.addNumber("zSpacing", grid->getZSpacing());
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::extrusionNode(Geometry *geometry)
{
    ExtrusionSurface *extrusion = (geometry != NULL && geometry->instanceOf(ExtrusionSurface::CLASS) ? (ExtrusionSurface *)geometry : (ExtrusionSurface *)NULL);
    ArrayList<double> orientation;
    for ( long i = 0; i < extrusion->getOrientationAxes().size(); i++ ) {
        const Vector3Dd &axis = extrusion->getOrientationAxes().get(i);
        orientation.add(axis.x());
        orientation.add(axis.y());
        orientation.add(axis.z());
        orientation.add(extrusion->getOrientationAngles().get(i));
    }
    _WrlNodeBuilder builder("Extrusion", omittingDefaults);
    builder.addBoolean("beginCap", extrusion->hasBeginCap());
    builder.addBoolean("ccw", extrusion->isCcw());
    builder.addBoolean("convex", extrusion->isConvex());
    builder.addNumber("creaseAngle", extrusion->getCreaseAngle());
    builder.addNumbers("crossSection", numbersOf(extrusion->getCrossSection()));
    builder.addBoolean("endCap", extrusion->hasEndCap());
    builder.addNumbers("orientation", orientation);
    builder.addNumbers("scale", numbersOf(extrusion->getScales()));
    builder.addBoolean("solid", extrusion->isSolid());
    builder.addNumbers("spine", numbersOf(extrusion->getSpine()));
    return builder.build(nodes);
}

/// The polygons of the geometry through the map, without attributes; a reflection reverses them
const WrlNode *
_WrlGeometryNodeExporter::polygonsNode(Geometry *geometry, const Matrix4x4d &map)
{
    ArrayList<Vector3Dd> points;
    ArrayList<ArrayList<int> > faces;
    BOOLEAN closed = FALSE;
    if ( !polygonsOf(geometry, &points, &faces, &closed) ) {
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
@param closed true for the boundary of a volume
@return false when it has none
*/
BOOLEAN
_WrlGeometryNodeExporter::polygonsOf(Geometry *geometry, ArrayList<Vector3Dd> *points,
    ArrayList<ArrayList<int> > *faces, BOOLEAN *closed)
{
    TriangleMesh *triangles = (geometry != NULL && geometry->instanceOf(TriangleMesh::CLASS) ? (TriangleMesh *)geometry : (TriangleMesh *)NULL);
    QuadMesh *quads = (geometry != NULL && geometry->instanceOf(QuadMesh::CLASS) ? (QuadMesh *)geometry : (QuadMesh *)NULL);
    PolygonMesh *polygons = (geometry != NULL && geometry->instanceOf(PolygonMesh::CLASS) ? (PolygonMesh *)geometry : (PolygonMesh *)NULL);
    PolygonalSurface *surface = (geometry != NULL && geometry->instanceOf(PolygonalSurface::CLASS) ? (PolygonalSurface *)geometry : (PolygonalSurface *)NULL);
    Volume *volume = (geometry != NULL && geometry->instanceOf(Volume::CLASS) ? (Volume *)geometry : (Volume *)NULL);
    *closed = volume != NULL;
    if ( triangles != NULL || quads != NULL ) {
        const ArrayList<double> &positions = triangles != NULL ? triangles->getVertexPositionsView() :
            quads->getVertexPositions();
        int corners = triangles != NULL ? 3 : 4;
        const ArrayList<int> &indexes = triangles != NULL ? triangles->getTriangleIndexesView() :
            quads->getQuadIndices();
        long i;
        for ( i = 0; i + 2 < positions.size(); i += 3 ) {
            points->add(Vector3Dd(positions.get(i), positions.get(i + 1), positions.get(i + 2)));
        }
        for ( i = 0; i + corners <= indexes.size(); i += corners ) {
            ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces->add(face);
        }
    } else if ( polygons != NULL ) {
        for ( int v = 0; v < polygons->getVertexCount(); v++ ) {
            points->add(polygons->getPosition(v));
        }
        for ( int f = 0; f < polygons->getFaceCount(); f++ ) {
            faces->add(polygons->getFace(f));
        }
    } else if ( surface != NULL || volume != NULL ) {
        PolyhedralBoundedSolid *solid = surface != NULL ? surface->exportToPolyhedralBoundedSolid() :
            volume->exportToPolyhedralBoundedSolid();
        if ( solid != NULL ) {
            addBrepPolygons(solid, points, faces);
        }
        if ( solid != geometry ) {
            delete solid;
        }
    } else {
        TriangleMeshGroup group;
        if ( GeometryTriangulator::exportToTriangleMeshGroup(geometry, group) ) {
            for ( long m = 0; m < group.getMeshes().size(); m++ ) {
                ArrayList<ArrayList<int> > meshFaces;
                ArrayList<Vector3Dd> meshPoints;
                BOOLEAN meshClosed = FALSE;
                polygonsOf(&group.getMeshes().get(m), &meshPoints, &meshFaces, &meshClosed);
                int offset = (int)points->size();
                points->addAll(meshPoints);
                for ( long f = 0; f < meshFaces.size(); f++ ) {
                    ArrayList<int> face;
                    for ( long k = 0; k < meshFaces.get(f).size(); k++ ) {
                        face.add(offset + meshFaces.get(f).get(k));
                    }
                    faces->add(face);
                }
            }
        }
    }
    return faces->size() > 0;
}

int
_WrlGeometryNodeExporter::indexOf(const _PolyhedralBoundedSolidVertex *vertex, ArrayList<Vector3Dd> *points,
    HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes)
{
    const int *known = indexes->get(vertex);
    if ( known != NULL ) {
        return *known;
    }
    int index = (int)points->size();
    points->add(vertex->getPosition());
    indexes->put(vertex, index);
    return index;
}

/**
One polygon per face with one loop. A face with holes is triangulated in
its plane, since an IndexedFaceSet has no holes. Faces without area (the
wires and points of curves) are left out.
*/
void
_WrlGeometryNodeExporter::addBrepPolygons(PolyhedralBoundedSolid *solid, ArrayList<Vector3Dd> *points,
    ArrayList<ArrayList<int> > *faces)
{
    HashMap<const _PolyhedralBoundedSolidVertex *, int> indexes;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        if ( face->getBoundariesList().size() == 0 || !face->hasContainingPlane() ) {
            continue;
        }
        if ( face->getBoundariesList().size() > 1 ) {
            addTriangulatedFace(face, points, faces, &indexes);
            continue;
        }
        _PolyhedralBoundedSolidHalfEdge *start = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge *current = start;
        ArrayList<int> polygon;
        do {
            if ( current == NULL || current->getStartingVertex() == NULL ) {
                polygon.clear();
                break;
            }
            polygon.add(indexOf(current->getStartingVertex(), points, &indexes));
            current = current->next();
        } while ( current != start );
        if ( polygon.size() >= 3 ) {
            faces->add(polygon);
        }
    }
}

void
_WrlGeometryNodeExporter::addTriangulatedFace(_PolyhedralBoundedSolidFace *face, ArrayList<Vector3Dd> *points,
    ArrayList<ArrayList<int> > *faces,
    HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes)
{
    // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
    Vector3Dd n = face->getContainingPlane()->getNormal().normalized();
    Vector3Dd reference = fabs(n.x()) <= fabs(n.y()) && fabs(n.x()) <= fabs(n.z()) ?
        Vector3Dd(1, 0, 0) : (fabs(n.y()) <= fabs(n.z()) ? Vector3Dd(0, 1, 0) : Vector3Dd(0, 0, 1));
    Vector3Dd u = reference.crossProduct(n).normalized();
    Vector3Dd v = n.crossProduct(u);
    Vector3Dd origin = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge()->getStartingVertex()->getPosition();

    Polygon2D polygon;
    ArrayList<int> ids;
    for ( long l = 0; l < face->getBoundariesList().size(); l++ ) {
        if ( l > 0 ) {
            polygon.nextLoop();
        }
        _PolyhedralBoundedSolidHalfEdge *start = face->getBoundariesList().get(l)->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge *current = start;
        do {
            if ( current == NULL || current->getStartingVertex() == NULL ) {
                return;
            }
            Vector3Dd d = current->getStartingVertex()->getPosition().subtract(origin);
            polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
            ids.add(indexOf(current->getStartingVertex(), points, indexes));
            current = current->next();
        } while ( current != start );
    }
    MonotoneDecompositionTriangulator triangulator;
    PolygonTriangulation triangulation = triangulator.triangulate(polygon);
    for ( long k = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++ ) {
        const Vector2Dd &added = triangulation.getVertex(k);
        ids.add((int)points->size());
        points->add(origin.add(u.multiply(added.x())).add(v.multiply(added.y())));
    }
    for ( long t = 0; t < triangulation.getTriangleCount(); t++ ) {
        ArrayList<int> triangle;
        for ( int corner = 0; corner < 3; corner++ ) {
            triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
        }
        faces->add(triangle);
    }
}

//= Geometry ==================================================================

const WrlNode *
_WrlGeometryNodeExporter::exportGeometry(Geometry *geometry, Matrix4x4d *local,
    ArrayList<String> *losses)
{
    *local = Matrix4x4d();
    Sphere *sphere = (geometry != NULL && geometry->instanceOf(Sphere::CLASS) ? (Sphere *)geometry : (Sphere *)NULL);
    Box *box = (geometry != NULL && geometry->instanceOf(Box::CLASS) ? (Box *)geometry : (Box *)NULL);
    Cone *cone = (geometry != NULL && geometry->instanceOf(Cone::CLASS) ? (Cone *)geometry : (Cone *)NULL);
    if ( sphere != NULL ) {
        // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1)));
        _WrlNodeBuilder builder("Sphere", omittingDefaults);
        builder.addNumber("radius", sphere->getRadius());
        return builder.build(nodes);
    }
    if ( box != NULL ) {
        // A VRML Box is centred on the origin
        *local = Matrix4x4d().translation(box->getCenter().multiply(-1.0));
        _WrlNodeBuilder builder("Box", omittingDefaults);
        builder.addVector("size", box->getSize());
        return builder.build(nodes);
    }
    BOOLEAN cylinder = cone != NULL && cone->getBottomRadius() > 0.0 &&
        cone->getTopRadius() == cone->getBottomRadius();
    BOOLEAN pointed = cone != NULL && cone->getBottomRadius() > 0.0 && cone->getTopRadius() == 0.0;
    if ( cylinder || pointed ) {
        // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().translation(0, 0, -cone->getHeight() / 2.0));
        _WrlNodeBuilder builder(cylinder ? "Cylinder" : "Cone", omittingDefaults);
        builder.addNumber(cylinder ? "radius" : "bottomRadius", cone->getBottomRadius());
        builder.addNumber("height", cone->getHeight());
        builder.addBoolean("side", cone->hasSide());
        builder.addBoolean("bottom", cone->hasBottom());
        if ( cylinder ) {
            builder.addBoolean("top", cone->hasTop());
        }
        return builder.build(nodes);
    }
    const WrlNode *mesh = meshNode(geometry);
    if ( mesh != NULL ) {
        return mesh;
    }
    if ( (geometry != NULL && geometry->instanceOf(ElevationGridSurface::CLASS)) ) {
        return elevationGridNode(geometry);
    }
    if ( (geometry != NULL && geometry->instanceOf(ExtrusionSurface::CLASS)) ) {
        return extrusionNode(geometry);
    }
    PolylineSet *lines = (geometry != NULL && geometry->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)geometry : (PolylineSet *)NULL);
    if ( lines != NULL ) {
        return lineSetNode(lines->getPoints(), lines->getPolylines(), lines->getColors(), lines->isColorPerVertex());
    }
    PointCloud *cloud = (geometry != NULL && geometry->instanceOf(PointCloud::CLASS) ? (PointCloud *)geometry : (PointCloud *)NULL);
    if ( cloud != NULL ) {
        return pointSetNode(cloud->getPoints(), cloud->getColors());
    }
    const WrlNode *polygons = polygonsNode(geometry, Matrix4x4d());
    losses->add(polygons != NULL ?
        String(cone != NULL ? "a truncated Cone" : "a geometry with no VRML node") +
            " is written as an IndexedFaceSet of its polygons" :
        String("a geometry with no VRML node and no polygons is left out"));
    return polygons;
}

const WrlNode *
_WrlGeometryNodeExporter::exportPlaced(Geometry *geometry, const Matrix4x4d &placement)
{
    PolylineSet *lines = (geometry != NULL && geometry->instanceOf(PolylineSet::CLASS) ? (PolylineSet *)geometry : (PolylineSet *)NULL);
    if ( lines != NULL ) {
        return lineSetNode(mapped(lines->getPoints(), placement), lines->getPolylines(), lines->getColors(),
            lines->isColorPerVertex());
    }
    PointCloud *cloud = (geometry != NULL && geometry->instanceOf(PointCloud::CLASS) ? (PointCloud *)geometry : (PointCloud *)NULL);
    if ( cloud != NULL ) {
        return pointSetNode(mapped(cloud->getPoints(), placement), cloud->getColors());
    }
    return polygonsNode(geometry, placement);
}
