#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

/*
C++ counterpart of Java's `HiddenLineRendererTest`: regression test for APPEL
hidden-line rendering over polyhedral bounded solid fixtures. See there the
defects each case guards against. The oracles are written from scratch,
independent of the visibility code of the kernel.
*/
namespace {

typedef HiddenLineRenderer::AppelAlgorithmDump Dump;
typedef HiddenLineRenderer::AppelEdgeDump EdgeDump;
typedef HiddenLineRenderer::AppelSegmentDump SegmentDump;
typedef std::vector<Vector3Dd> Polygon;

double toRadians(double degrees)
{
    return degrees * 3.14159265358979323846 / 180.0;
}

Matrix4x4d axisRotation(double degrees, double x, double y, double z)
{
    return Matrix4x4d().axisRotation(toRadians(degrees), x, y, z);
}

/** The rotation Rz * Rx * Ry of the angles about z, x and y, in degrees. */
Matrix4x4d bowlRotation(const int angles[3])
{
    return axisRotation(angles[0], 0, 0, 1).multiply(axisRotation(angles[1], 1, 0, 0))
        .multiply(axisRotation(angles[2], 0, 1, 0));
}

Camera createFeaturedCamera()
{
    Camera camera;
    camera.setPosition(Vector3Dd(2.0, -1.0, 2.0));
    camera.setRotation(Matrix4x4d().eulerAnglesRotation(toRadians(135.0), toRadians(-35.0), 0.0));
    camera.updateVectors();
    return camera;
}

PolyhedralBoundedSolid* readKurlanderBowl()
{
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/solids/kurlanderBowl.step");
    return StepReader::readSolid(&file);
}

/** A scene of one body, that refers to a solid of the test. */
class SingleBodyScene {
public:
    SimpleBody body;
    java::ArrayList<SimpleBody*> bodies;
    Calligraphic2DBuffer lines[3];

    SingleBodyScene(PolyhedralBoundedSolid* solid, const Matrix4x4d& rotation)
    {
        body.setGeometryReference(solid);
        body.setPosition(Vector3Dd());
        body.setRotation(rotation);
        body.setRotationInverse(rotation.inverse());
        bodies.add(&body);
    }

    void render(const Camera& camera)
    {
        HiddenLineRenderer::executeAppelAlgorithm(bodies, &camera, &lines[0], &lines[1], &lines[2]);
    }

    void render(const Camera& camera, Dump& dump)
    {
        HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(bodies, &camera, &lines[0], &lines[1], &lines[2],
            dump);
    }
};

bool isVisible(const SegmentDump& segment)
{
    return segment.getClassification().equals("visible");
}

/** The class of the segment of an edge at a parameter; not visible if there is none. */
bool isVisibleAt(const EdgeDump& edge, double t)
{
    for ( long j = 0; j < edge.getSegments().size(); j++ ) {
        const SegmentDump& segment = edge.getSegments().get(j);
        if ( t >= segment.getTStart() - 1e-9 && t <= segment.getTEnd() + 1e-9 ) {
            return isVisible(segment);
        }
    }
    return false;
}

//= Polygons ================================================================

int droppedAxis(const Vector3Dd& n)
{
    const double ax = std::fabs(n.x());
    const double ay = std::fabs(n.y());
    const double az = std::fabs(n.z());
    return (ax >= ay && ax >= az) ? 0 : ((ay >= az) ? 1 : 2);
}

double projectionOf(const Vector3Dd& v, int drop, bool first)
{
    if ( drop == 0 ) {
        return first ? v.y() : v.z();
    }
    if ( drop == 1 ) {
        return first ? v.z() : v.x();
    }
    return first ? v.x() : v.y();
}

double pointSegmentDistance2D(double px, double py, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax;
    const double dy = by - ay;
    const double lengthSquared = dx * dx + dy * dy;
    if ( lengthSquared < 1e-18 ) {
        return std::hypot(px - ax, py - ay);
    }
    double s = ((px - ax) * dx + (py - ay) * dy) / lengthSquared;
    s = std::max(0.0, std::min(1.0, s));
    return std::hypot(px - (ax + s * dx), py - (ay + s * dy));
}

/** The loops of a face, in the coordinates of a transformation. */
std::vector<Polygon> loopsOf(_PolyhedralBoundedSolidFace* face, const Matrix4x4d& m)
{
    std::vector<Polygon> loops;
    for ( int i = 0; i < (int)face->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(i);
        if ( loop == nullptr || loop->getBoundaryStartHalfEdge() == nullptr ) {
            continue;
        }
        Polygon polygon;
        _PolyhedralBoundedSolidHalfEdge* he = loop->getBoundaryStartHalfEdge();
        do {
            polygon.push_back(m.multiply(he->getStartingVertex()->getPosition()));
            he = he->next();
        } while ( he != nullptr && he != loop->getBoundaryStartHalfEdge() );
        loops.push_back(polygon);
    }
    return loops;
}

/** Even-odd rule over all the loops, in the projection closest to the face. */
bool loopsContain(const std::vector<Polygon>& loops, const Vector3Dd& n, const Vector3Dd& p)
{
    const int drop = droppedAxis(n);
    const double pu = projectionOf(p, drop, true);
    const double pv = projectionOf(p, drop, false);
    bool inside = false;
    for ( size_t l = 0; l < loops.size(); l++ ) {
        for ( size_t i = 0; i < loops[l].size(); i++ ) {
            const Vector3Dd& a = loops[l][i];
            const Vector3Dd& b = loops[l][(i + 1) % loops[l].size()];
            const double au = projectionOf(a, drop, true);
            const double av = projectionOf(a, drop, false);
            const double bu = projectionOf(b, drop, true);
            const double bv = projectionOf(b, drop, false);
            if ( (av > pv) != (bv > pv) && pu < au + (pv - av) / (bv - av) * (bu - au) ) {
                inside = !inside;
            }
        }
    }
    return inside;
}

double distanceToLoops(const std::vector<Polygon>& loops, const Vector3Dd& n, const Vector3Dd& p)
{
    const int drop = droppedAxis(n);
    double best = 1e300;
    for ( size_t l = 0; l < loops.size(); l++ ) {
        for ( size_t i = 0; i < loops[l].size(); i++ ) {
            const Vector3Dd& a = loops[l][i];
            const Vector3Dd& b = loops[l][(i + 1) % loops[l].size()];
            best = std::min(best, pointSegmentDistance2D(projectionOf(p, drop, true), projectionOf(p, drop, false),
                projectionOf(a, drop, true), projectionOf(a, drop, false),
                projectionOf(b, drop, true), projectionOf(b, drop, false)));
        }
    }
    return best;
}

/** @return the unit Newell normal, or a null vector for a degenerate polygon */
Vector3Dd newellNormal(const Polygon& polygon)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    for ( size_t i = 0; i < polygon.size(); i++ ) {
        const Vector3Dd& a = polygon[i];
        const Vector3Dd& b = polygon[(i + 1) % polygon.size()];
        nx += (a.y() - b.y()) * (a.z() + b.z());
        ny += (a.z() - b.z()) * (a.x() + b.x());
        nz += (a.x() - b.x()) * (a.y() + b.y());
    }
    const Vector3Dd n(nx, ny, nz);
    return n.length() < 1e-12 ? Vector3Dd(0, 0, 0) : n.normalized();
}

//= Oracles =================================================================

/** The faces of a solid and their planes, taken once for many queries. */
class SolidFaces {
public:
    std::vector< std::vector<Polygon> > loops;
    std::vector<InfinitePlane> planes;

    explicit SolidFaces(PolyhedralBoundedSolid* solid)
    {
        for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
            InfinitePlane* plane = face->getContainingPlane();
            if ( plane == nullptr ) {
                continue;
            }
            planes.push_back(*plane);
            loops.push_back(loopsOf(face, Matrix4x4d()));
            delete plane;
        }
    }
};

int naiveQi(const SolidFaces& faces, const Vector3Dd& eye, const Vector3Dd& target)
{
    Vector3Dd d = target.subtract(eye);
    const double t0 = d.length();
    d = d.multiply(1.0 / t0);
    int qi = 0;
    for ( size_t i = 0; i < faces.planes.size(); i++ ) {
        const Vector3Dd n = faces.planes[i].getNormal().normalized();
        const double denominator = d.dotProduct(n);
        if ( std::fabs(denominator) < 1e-9 || denominator >= 0.0 || faces.loops[i].empty() ) {
            continue;
        }
        const double t = faces.loops[i][0][0].subtract(eye).dotProduct(n) / denominator;
        if ( t <= 1e-6 || t >= t0 - 1e-6 ) {
            continue;
        }
        if ( loopsContain(faces.loops[i], n, eye.add(d.multiply(t))) ) {
            qi++;
        }
    }
    return qi;
}

/**
@return the occluder count the four jittered lines of sight agree on, or -1
when they disagree (the target is essentially on a silhouette)
*/
int jitteredQi(const SolidFaces& faces, const Vector3Dd& eye, const Vector3Dd& target)
{
    Vector3Dd d = target.subtract(eye);
    const double t0 = d.length();
    if ( t0 < 1e-9 ) {
        return 0;
    }
    d = d.multiply(1.0 / t0);
    const Vector3Dd helper = std::fabs(d.x()) < 0.9 ? Vector3Dd(1.0, 0.0, 0.0) : Vector3Dd(0.0, 1.0, 0.0);
    const Vector3Dd u = d.crossProduct(helper).normalized();
    const Vector3Dd v = d.crossProduct(u).normalized();
    const double delta = t0 * 1.0e-4;
    const int first = naiveQi(faces, eye, target.add(u.multiply(delta)));
    if ( naiveQi(faces, eye, target.add(u.multiply(-delta))) != first ||
         naiveQi(faces, eye, target.add(v.multiply(delta))) != first ||
         naiveQi(faces, eye, target.add(v.multiply(-delta))) != first ) {
        return -1;
    }
    return first;
}

/**
Visibility without jitter of a point on the surface of a rotated solid, from
the outer loops of its faces.
@return 0 if visible, 1 if occluded, or -1 when a crossing lands on a face
boundary (a silhouette grazing), which is ambiguous
*/
int crossingQi(PolyhedralBoundedSolid* solid, const Matrix4x4d& m, const Vector3Dd& eye, const Vector3Dd& target)
{
    Vector3Dd d = target.subtract(eye);
    const double t0 = d.length();
    if ( t0 < 1e-9 ) {
        return 0;
    }
    d = d.multiply(1.0 / t0);
    const double pull = t0 * 5.0e-4;
    bool occluded = false;
    for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
        std::vector<Polygon> loops = loopsOf(solid->getPolygonsList().get(i), m);
        if ( loops.empty() || loops[0].size() < 3 ) {
            continue;
        }
        loops.resize(1);
        const Vector3Dd n = newellNormal(loops[0]);
        const double denominator = d.dotProduct(n);
        if ( std::fabs(denominator) < 1e-9 ) {
            continue;
        }
        const double t = loops[0][0].subtract(eye).dotProduct(n) / denominator;
        if ( t <= pull || t >= t0 - pull ) {
            continue;
        }
        const Vector3Dd p = eye.add(d.multiply(t));
        if ( distanceToLoops(loops, n, p) < pull ) {
            return -1;
        }
        occluded = occluded || loopsContain(loops, n, p);
    }
    return occluded ? 1 : 0;
}

/**
The number of faces turned to the eye whose polygon the line of sight crosses
strictly between the eye and the point, all in the coordinates of the solid; or
-1 when the line of sight passes by the boundary of one of them.
*/
int planesQi(const SolidFaces& faces, const Vector3Dd& eye, const Vector3Dd& point)
{
    const double tolerance = 1e-9;
    int qi = 0;
    for ( size_t i = 0; i < faces.planes.size(); i++ ) {
        const double eyeDistance = faces.planes[i].pointDistance(eye);
        const double pointDistance = faces.planes[i].pointDistance(point);
        if ( eyeDistance <= tolerance || pointDistance >= -tolerance ) {
            continue;
        }
        const Vector3Dd crossing =
            eye.add(point.subtract(eye).multiply(eyeDistance / (eyeDistance - pointDistance)));
        const Vector3Dd n = faces.planes[i].getNormal();
        if ( distanceToLoops(faces.loops[i], n, crossing) <= tolerance ) {
            return -1;
        }
        if ( loopsContain(faces.loops[i], n, crossing) ) {
            qi++;
        }
    }
    return qi;
}

// The APPE1967 featured object is the union of 12 axis-aligned boxes
// (center x,y,z; half-extent x,y,z), giving a trivial, trustworthy
// point-in-solid for ground-truth visibility.
const double FEATURED_BOXES[12][6] = {
    {0.5, 0.1, 0.1, 0.5, 0.1, 0.1}, {0.5, 0.9, 0.1, 0.5, 0.1, 0.1},
    {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.9, 0.5, 0.1, 0.1, 0.5, 0.1},
    {0.1, 0.5, 0.1, 0.1, 0.5, 0.1}, {0.1, 0.5, 0.9, 0.1, 0.5, 0.1},
    {0.1, 0.1, 0.5, 0.1, 0.1, 0.5}, {0.1, 0.9, 0.5, 0.1, 0.1, 0.5},
    {0.3, 0.5, 0.5, 0.3, 0.1, 0.1}, {0.5, 0.5, 0.5, 0.1, 0.1, 0.5},
    {0.7, 0.5, 0.9, 0.3, 0.1, 0.1}, {0.9, 0.5, 0.9, 0.1, 0.5, 0.1}
};

bool insideFeatured(double x, double y, double z)
{
    for ( int i = 0; i < 12; i++ ) {
        const double* b = FEATURED_BOXES[i];
        if ( std::fabs(x - b[0]) <= b[3] - 1e-7 && std::fabs(y - b[1]) <= b[4] - 1e-7 &&
             std::fabs(z - b[2]) <= b[5] - 1e-7 ) {
            return true;
        }
    }
    return false;
}

const double MANT1986_PROFILE[7][2] = {
    {0.00, 0.00}, {0.94, 0.00}, {0.94, 0.46}, {0.60, 0.30}, {0.37, 0.30}, {0.18, 0.46}, {0.00, 0.30}
};

bool insideMant1986(double x, double y, double z)
{
    if ( y <= 1e-6 || y >= 0.4 - 1e-6 ) {
        return false;
    }
    bool inside = false;
    for ( int k = 0; k < 7; k++ ) {
        const double* a = MANT1986_PROFILE[k];
        const double* b = MANT1986_PROFILE[(k + 1) % 7];
        if ( (a[1] > z) != (b[1] > z) && x < (b[0] - a[0]) * (z - a[1]) / (b[1] - a[1]) + a[0] ) {
            inside = !inside;
        }
    }
    return inside;
}

/**
Marches the line of sight of a point of an edge, in the coordinates of the
solid (`eye` and the ends of the edge are taken to them by the caller).
*/
bool isOccludedAt(bool (*inside)(double, double, double), const Vector3Dd& eye, const Vector3Dd& start,
                  const Vector3Dd& end, double t)
{
    const Vector3Dd d = start.multiply(1.0 - t).add(end.multiply(t)).subtract(eye);
    const double o[3] = {eye.x(), eye.y(), eye.z()};
    const double v[3] = {d.x(), d.y(), d.z()};
    const int n = 3000;
    for ( int i = 1; i < n; i++ ) {
        const double s = (double)i / n;
        if ( s >= 1.0 - 3e-4 ) {
            break;
        }
        if ( inside(o[0] + s * v[0], o[1] + s * v[1], o[2] + s * v[2]) ) {
            return true;
        }
    }
    return false;
}

/**
Compares an edge with the ground truth at many samples, without the ones at
the band around each true transition of its visibility.
*/
std::string mismatchesOf(const EdgeDump& edge, bool (*inside)(double, double, double), const Matrix4x4d& inverse,
                         const Vector3Dd& worldEye, int samples)
{
    const Vector3Dd eye = inverse.multiply(worldEye);
    const Vector3Dd start = inverse.multiply(edge.getStart());
    const Vector3Dd end = inverse.multiply(edge.getEnd());
    const double band = 1.5 / samples;
    std::ostringstream bad;
    for ( int k = 1; k < samples; k++ ) {
        const double t = (double)k / samples;
        const bool occluded = isOccludedAt(inside, eye, start, end, t);
        if ( isOccludedAt(inside, eye, start, end, t - band) != occluded ||
             isOccludedAt(inside, eye, start, end, t + band) != occluded ) {
            continue;
        }
        if ( isVisibleAt(edge, t) == occluded ) {
            bad << "edge=" << edge.getEdgeIndex() << " t=" << t << " truth=" << (occluded ? "hidden" : "visible") << "\n";
        }
    }
    return bad.str();
}

/**
+1 if the face (by id) is front-facing from the eye, -1 if back-facing, 0 if
near edge-on (ambiguous). Uses the outward Newell normal of the transformed
loop, independent of the plane code of the renderer.
*/
int faceFrontSign(PolyhedralBoundedSolid* solid, const Matrix4x4d& m, const Vector3Dd& eye, int faceId)
{
    for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( face->getId() != faceId ) {
            continue;
        }
        const std::vector<Polygon> loops = loopsOf(face, m);
        if ( loops.empty() || loops[0].size() < 3 ) {
            return 0;
        }
        Vector3Dd centroid(0, 0, 0);
        for ( size_t k = 0; k < loops[0].size(); k++ ) {
            centroid = centroid.add(loops[0][k].multiply(1.0 / loops[0].size()));
        }
        const Vector3Dd toEye = eye.subtract(centroid);
        const double cosine = newellNormal(loops[0]).dotProduct(toEye) / (toEye.length() + 1e-18);
        return std::fabs(cosine) < 1.0e-3 ? 0 : (cosine > 0.0 ? 1 : -1);
    }
    return 0;
}

//= Line sets ===============================================================

class Line {
public:
    double coordinates[4];
};

std::vector<Line> linesOf(const Calligraphic2DBuffer& buffer)
{
    std::vector<Line> lines(buffer.getNumLines());
    for ( int i = 0; i < buffer.getNumLines(); i++ ) {
        buffer.get2DLine(i, lines[i].coordinates[0], lines[i].coordinates[1], lines[i].coordinates[2], lines[i].coordinates[3]);
    }
    return lines;
}

/** The same ends to 2e-6, in either direction. */
bool isSameLine(const Line& a, const Line& b)
{
    bool same = true;
    bool reversed = true;
    for ( int k = 0; k < 4; k++ ) {
        same = same && std::fabs(a.coordinates[k] - b.coordinates[k]) <= 2e-6;
        reversed = reversed && std::fabs(a.coordinates[k] - b.coordinates[(k + 2) % 4]) <= 2e-6;
    }
    return same || reversed;
}

int countUnmatched(const std::vector<Line>& saved, const std::vector<Line>& drawn)
{
    std::vector<bool> used(drawn.size(), false);
    int unmatched = 0;
    for ( size_t s = 0; s < saved.size(); s++ ) {
        bool found = false;
        for ( size_t i = 0; i < drawn.size() && !found; i++ ) {
            if ( !used[i] && isSameLine(saved[s], drawn[i]) ) {
                used[i] = true;
                found = true;
            }
        }
        unmatched += found ? 0 : 1;
    }
    return unmatched;
}

bool allCoordinatesAreFinite(const Calligraphic2DBuffer& buffer)
{
    const std::vector<Line> lines = linesOf(buffer);
    for ( size_t i = 0; i < lines.size(); i++ ) {
        for ( int k = 0; k < 4; k++ ) {
            if ( !std::isfinite(lines[i].coordinates[k]) ) {
                return false;
            }
        }
    }
    return true;
}

bool isSameSegment(const Vector3Dd& a0, const Vector3Dd& a1, const Vector3Dd& b0, const Vector3Dd& b1)
{
    return (a0.subtract(b0).length() <= 1e-6 && a1.subtract(b1).length() <= 1e-6) ||
        (a0.subtract(b1).length() <= 1e-6 && a1.subtract(b0).length() <= 1e-6);
}

}

TEST(HiddenLineRendererTest, given_appe1967FeaturedSolid_when_executingAppelAlgorithm_then_allGeneratedLinesStayFinite)
{
    // 1. Arrange
    std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectAPPE1967_3());
    ASSERT_TRUE(solid != nullptr);
    SingleBodyScene scene(solid.get(), Matrix4x4d());

    // Action
    scene.render(createFeaturedCamera());

    // Assert
    for ( int set = 0; set < 3; set++ ) {
        EXPECT_GT(scene.lines[set].getNumLines(), 0);
        EXPECT_TRUE(allCoordinatesAreFinite(scene.lines[set]));
    }
}

TEST(HiddenLineRendererTest, given_concaveKurlanderBowl_when_classifyingSegments_then_visibilityMatchesMidpointQI)
{
    // 1. Arrange
    std::unique_ptr<PolyhedralBoundedSolid> solid(readKurlanderBowl());
    ASSERT_TRUE(solid != nullptr);
    SingleBodyScene scene(solid.get(), Matrix4x4d());
    Dump dump;

    // Action
    scene.render(createFeaturedCamera(), dump);

    // Assert
    EXPECT_GT(dump.getEdges().size(), 0);
    for ( long i = 0; i < dump.getEdges().size(); i++ ) {
        const EdgeDump& edge = dump.getEdges().get(i);
        for ( long j = 0; j < edge.getSegments().size(); j++ ) {
            const SegmentDump& segment = edge.getSegments().get(j);
            EXPECT_EQ(segment.getMidpointQuantitativeInvisibility() == 0, isVisible(segment)) << "edge " <<
                edge.getEdgeIndex() << " (" << edge.getEdgeTypeName().c_str() << "), segment " << j;
        }
    }
}

TEST(HiddenLineRendererTest, given_rotatedKurlanderBowl_when_dumpingEdges_then_worldEndpointsStayOnTransformedEdges)
{
    // 1. Arrange
    std::unique_ptr<PolyhedralBoundedSolid> solid(readKurlanderBowl());
    ASSERT_TRUE(solid != nullptr);
    SingleBodyScene scene(solid.get(), axisRotation(27.0, 0.0, 0.0, 1.0));
    const Matrix4x4d m = scene.body.getTransformationMatrix();
    Dump dump;

    // Action
    scene.render(createFeaturedCamera(), dump);

    // Assert
    std::vector<Vector3Dd> ends;
    for ( int i = 0; i < (int)solid->getEdgesList().size(); i++ ) {
        _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(i);
        ends.push_back(m.multiply(edge->getLeftHalf()->getStartingVertex()->getPosition()));
        ends.push_back(m.multiply(edge->getRightHalf()->getStartingVertex()->getPosition()));
    }
    EXPECT_GT(dump.getEdges().size(), 0);
    for ( long i = 0; i < dump.getEdges().size(); i++ ) {
        const EdgeDump& edge = dump.getEdges().get(i);
        bool found = false;
        for ( size_t k = 0; k < ends.size() && !found; k += 2 ) {
            found = isSameSegment(edge.getStart(), edge.getEnd(), ends[k], ends[k + 1]);
        }
        EXPECT_TRUE(found) << "edge " << edge.getEdgeIndex();
    }
}

TEST(HiddenLineRendererTest, given_featuredObject_when_classifyingSegments_then_visibilityMatchesIndependentRayOracle)
{
    // 1. Arrange
    std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectAPPE1967_3());
    ASSERT_TRUE(solid != nullptr);
    SingleBodyScene scene(solid.get(), Matrix4x4d());
    const Camera camera = createFeaturedCamera();
    const SolidFaces faces(solid.get());
    Dump dump;
    int checked = 0;

    // Action
    scene.render(camera, dump);

    // Assert
    for ( long i = 0; i < dump.getEdges().size(); i++ ) {
        const EdgeDump& edge = dump.getEdges().get(i);
        for ( long j = 0; j < edge.getSegments().size(); j++ ) {
            const SegmentDump& segment = edge.getSegments().get(j);
            const int oracle = jitteredQi(faces, camera.getPosition(), segment.getMidpoint());
            if ( oracle < 0 ) {
                // True silhouette grazing: the point is ambiguous
                continue;
            }
            checked++;
            EXPECT_EQ(oracle == 0, isVisible(segment)) << "edge " << edge.getEdgeIndex() << ", segment " << j <<
                ", oracle QI " << oracle;
        }
    }
    EXPECT_GT(checked, 0);
}

TEST(HiddenLineRendererTest, given_splitTestPart1_atManyAngles_then_visibilityMatchesIndependentRayOracle)
{
    // 1. Arrange
    const double angles[6] = {0.0, 27.0, 73.0, 130.0, 211.0, 300.0};
    const Camera camera = createFeaturedCamera();

    for ( int a = 0; a < 6; a++ ) {
        std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectMANT1986_1());
        SingleBodyScene scene(solid.get(), axisRotation(angles[a], 0.0, 0.0, 1.0));
        const Matrix4x4d m = scene.body.getTransformationMatrix();
        Dump dump;

        // Action
        scene.render(camera, dump);

        // Assert
        for ( long i = 0; i < dump.getEdges().size(); i++ ) {
            const EdgeDump& edge = dump.getEdges().get(i);
            for ( long j = 0; j < edge.getSegments().size(); j++ ) {
                const SegmentDump& segment = edge.getSegments().get(j);
                const int oracle = crossingQi(solid.get(), m, camera.getPosition(), segment.getMidpoint());
                if ( oracle >= 0 ) {
                    EXPECT_EQ(oracle == 0, isVisible(segment)) << "angle " << angles[a] << ", edge " <<
                        edge.getEdgeIndex() << " (" << edge.getEdgeTypeName().c_str() << "), segment " << j;
                }
            }
        }
    }
}

TEST(HiddenLineRendererTest, given_featuredObject_atRotation_then_visibleEdgeNotPhantomHidden)
{
    // 1. Arrange
    std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectAPPE1967_3());
    ASSERT_TRUE(solid != nullptr);
    const Camera camera = createFeaturedCamera();
    SingleBodyScene scene(solid.get(), axisRotation(45.0, 0.0, 0.0, 1.0).multiply(axisRotation(60.0, 1.0, 0.0, 0.0)));
    const Matrix4x4d inverse = scene.body.getTransformationMatrix().inverse();
    Dump dump;

    // Action
    scene.render(camera, dump);

    // Assert
    const EdgeDump* edge = nullptr;
    for ( long i = 0; i < dump.getEdges().size(); i++ ) {
        if ( dump.getEdges().get(i).getEdgeIndex() == 31 ) {
            edge = &dump.getEdges().get(i);
        }
    }
    ASSERT_TRUE(edge != nullptr);
    EXPECT_EQ("", mismatchesOf(*edge, insideFeatured, inverse, camera.getPosition(), 30));
}

TEST(HiddenLineRendererTest, given_splitTestPart1_partialOcclusion_then_edgesClippedToGroundTruth)
{
    // 1. Arrange
    const int rotations[8][2] = {
        {135, 45}, {90, 120}, {105, 105}, {120, 75}, {150, 30}, {165, 15}, {75, 120}, {180, 0}
    };
    const Camera camera = createFeaturedCamera();

    for ( int r = 0; r < 8; r++ ) {
        std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectMANT1986_1());
        SingleBodyScene scene(solid.get(), axisRotation(rotations[r][0], 0.0, 0.0, 1.0)
            .multiply(axisRotation(rotations[r][1], 1.0, 0.0, 0.0)));
        const Matrix4x4d inverse = scene.body.getTransformationMatrix().inverse();
        Dump dump;

        // Action
        scene.render(camera, dump);

        // Assert
        for ( long i = 0; i < dump.getEdges().size(); i++ ) {
            EXPECT_EQ("", mismatchesOf(dump.getEdges().get(i), insideMant1986, inverse, camera.getPosition(), 40)) <<
                "rotation " << rotations[r][0] << " " << rotations[r][1];
        }
    }
}

TEST(HiddenLineRendererTest, given_splitTestPart1_atManyAngles_then_edgeTypesMatchIndependentFrontBack)
{
    // 1. Arrange
    // Z-only and tilted (Rz*Rx) orientations; the tilted ones present the
    // reflex corner of the notched cap to the camera
    const int rotations[12][2] = {
        {0, 0}, {27, 0}, {73, 0}, {130, 0}, {211, 0}, {300, 0},
        {105, 105}, {135, 45}, {150, 30}, {90, 120}, {120, 75}, {165, 15}
    };
    const Camera camera = createFeaturedCamera();

    for ( int a = 0; a < 12; a++ ) {
        std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectMANT1986_1());
        SingleBodyScene scene(solid.get(), axisRotation(rotations[a][0], 0.0, 0.0, 1.0)
            .multiply(axisRotation(rotations[a][1], 1.0, 0.0, 0.0)));
        const Matrix4x4d m = scene.body.getTransformationMatrix();
        Dump dump;

        // Action
        scene.render(camera, dump);

        // Assert
        for ( long i = 0; i < dump.getEdges().size(); i++ ) {
            const EdgeDump& edge = dump.getEdges().get(i);
            const int signA = faceFrontSign(solid.get(), m, camera.getPosition(), edge.getFace1Id());
            const int signB = faceFrontSign(solid.get(), m, camera.getPosition(), edge.getFace2Id());
            if ( signA == 0 || signB == 0 ) {
                continue;
            }
            const char* expected = signA > 0 && signB > 0 ? "visible" : signA > 0 || signB > 0 ? "contour" : "hidden";
            EXPECT_STREQ(expected, edge.getEdgeTypeName().c_str()) << "rotation " << rotations[a][0] << " " <<
                rotations[a][1] << ", edge " << edge.getEdgeIndex();
        }
    }
}

TEST(HiddenLineRendererTest, given_rotatedKurlanderBowl_when_classifyingSegments_then_visibilityMatchesAnIndependentOracle)
{
    // 1. Arrange
    const int rotations[5][3] = {{0, 0, 0}, {45, 0, 0}, {37, 180, 0}, {0, 90, 0}, {37, -30, 0}};
    std::unique_ptr<PolyhedralBoundedSolid> solid(readKurlanderBowl());
    ASSERT_TRUE(solid != nullptr);
    const Camera camera = createFeaturedCamera();
    const SolidFaces faces(solid.get());
    int checked = 0;

    for ( int r = 0; r < 5; r++ ) {
        const Matrix4x4d rotation = bowlRotation(rotations[r]);
        const Matrix4x4d inverse = rotation.inverse();
        const Vector3Dd eye = inverse.multiply(camera.getPosition());
        SingleBodyScene scene(solid.get(), rotation);
        Dump dump;

        // Action
        scene.render(camera, dump);

        // Assert
        for ( long i = 0; i < dump.getEdges().size(); i++ ) {
            const EdgeDump& edge = dump.getEdges().get(i);
            for ( long j = 0; j < edge.getSegments().size(); j++ ) {
                const SegmentDump& segment = edge.getSegments().get(j);
                if ( segment.getEnd().subtract(segment.getStart()).length() < 1e-4 ) {
                    continue;
                }
                const int qi = planesQi(faces, eye, inverse.multiply(segment.getMidpoint()));
                if ( qi < 0 ) {
                    continue;
                }
                checked++;
                EXPECT_EQ(qi == 0, isVisible(segment)) << "rotation " << rotations[r][0] << " " << rotations[r][1] <<
                    " " << rotations[r][2] << ", edge " << edge.getEdgeIndex() << " (" << edge.getEdgeTypeName().c_str() <<
                    "), segment [" << segment.getTStart() << ", " << segment.getTEnd() << "] with oracle QI " << qi;
            }
        }
    }
    EXPECT_GT(checked, 5 * 3000);
}

TEST(HiddenLineRendererTest, given_rotatedKurlanderBowl_when_executingAppelAlgorithm_then_drawsTheSavedLines)
{
    // 1. Arrange: views of the angles and the contour, visible and hidden lines
    std::unique_ptr<PolyhedralBoundedSolid> solid(readKurlanderBowl());
    ASSERT_TRUE(solid != nullptr);
    std::ifstream file(VITRAL_REPOSITORY_ROOT "/etc/solids/kurlanderBowlHiddenLines.txt");
    ASSERT_TRUE(file.is_open());
    int views = 0;
    std::string word;

    while ( file >> word ) {
        if ( word != "VIEW" ) {
            // A comment
            std::getline(file, word);
            continue;
        }
        int angles[3];
        file >> angles[0] >> angles[1] >> angles[2];
        SingleBodyScene scene(solid.get(), bowlRotation(angles));

        // Action
        scene.render(createFeaturedCamera());

        // Assert
        for ( int set = 0; set < 3; set++ ) {
            std::string name;
            size_t count = 0;
            file >> name >> count;
            std::vector<Line> saved(count);
            for ( size_t i = 0; i < count; i++ ) {
                file >> saved[i].coordinates[0] >> saved[i].coordinates[1] >> saved[i].coordinates[2] >> saved[i].coordinates[3];
            }
            ASSERT_FALSE(file.fail());
            EXPECT_EQ((int)count, scene.lines[set].getNumLines()) << "view " << views << ", " << name;
            EXPECT_EQ(0, countUnmatched(saved, linesOf(scene.lines[set]))) << "view " << views << ", " << name;
        }
        views++;
    }
    EXPECT_EQ(4, views);
}

TEST(HiddenLineRendererTest, given_orthogonalCamera_when_classifyingTheFacesOfABox_then_onlyTheDirectionOfViewCounts)
{
    // 1. Arrange: a camera that looks along +y
    Box box(1, 1, 1);
    std::unique_ptr<PolyhedralBoundedSolid> solid(box.exportToPolyhedralBoundedSolid());
    ASSERT_TRUE(solid != nullptr);
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera.setPosition(Vector3Dd(30, 0, 40));
    camera.updateVectors();
    int counts[3] = {0, 0, 0};

    // Action
    for ( int i = 0; i < (int)solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        const int side = HiddenLineRenderer::isFaceVisibleFromCamera(face, &camera);
        const double ny = newellNormal(loopsOf(face, Matrix4x4d())[0]).y();

        // Assert
        EXPECT_NEAR(-ny, side, 1e-9);
        counts[side + 1]++;
    }
    EXPECT_EQ(1, counts[0]);
    EXPECT_EQ(4, counts[1]);
    EXPECT_EQ(1, counts[2]);
}

TEST(HiddenLineRendererTest, given_bodiesThatAreNotSolids_when_executingAppelAlgorithm_then_theyAreIgnored)
{
    // 1. Arrange: a solid, alone and with a surface and a body without geometry
    std::unique_ptr<PolyhedralBoundedSolid> solid(SimpleTestGeometryLibrary::createTestObjectMANT1986_1());
    SingleBodyScene alone(solid.get(), Matrix4x4d());
    SingleBodyScene mixed(solid.get(), Matrix4x4d());
    InfinitePlane plane(0, 0, 1, -1);
    SimpleBody surface;
    surface.setGeometryReference(&plane);
    SimpleBody empty;
    mixed.bodies.add(&surface);
    mixed.bodies.add(&empty);

    // Action
    alone.render(createFeaturedCamera());
    mixed.render(createFeaturedCamera());

    // Assert
    for ( int set = 0; set < 3; set++ ) {
        EXPECT_EQ(alone.lines[set].getNumLines(), mixed.lines[set].getNumLines());
        EXPECT_EQ(0, countUnmatched(linesOf(alone.lines[set]), linesOf(mixed.lines[set])));
    }
    EXPECT_STREQ("unknown", HiddenLineRenderer::edgeTypeName(-1).c_str());
}
