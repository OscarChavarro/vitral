//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"

PolygonMesh::PolygonMesh(const ArrayList<Vector3Dd>& positions,
    const ArrayList<ArrayList<int> >& faces) :
    positions(positions), faces(faces), normals(), colors(), uvs(),
    convex(FALSE), solid(FALSE), creaseAngle(0.0), valid(FALSE)
{
    computeDerivedData();
}

PolygonMesh::PolygonMesh(const ArrayList<Vector3Dd>& positions,
    const ArrayList<ArrayList<int> >& faces,
    const ArrayList<Vector3Dd>& normals,
    const ArrayList<ColorRgb>& colors,
    const ArrayList<Vector2Dd>& uvs,
    BOOLEAN convex, BOOLEAN solid, double creaseAngle) :
    positions(positions), faces(faces), normals(normals), colors(colors),
    uvs(uvs), convex(convex), solid(solid), creaseAngle(creaseAngle),
    valid(FALSE)
{
    computeDerivedData();
}

void
PolygonMesh::computeDerivedData()
{
    long n = positions.size();
    valid = (normals.size() == 0 || normals.size() == n) &&
        (colors.size() == 0 || colors.size() == n) &&
        (uvs.size() == 0 || uvs.size() == n);
    BOOLEAN first = TRUE;
    for ( long f = 0; f < faces.size(); f++ ) {
        const ArrayList<int>& face = faces.get(f);
        // Newell's normal, right for any planar polygon, convex or not
        double nx = 0;
        double ny = 0;
        double nz = 0;
        BOOLEAN faceValid = face.size() >= 3;
        for ( long i = 0; faceValid && i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            if ( a < 0 || a >= n || b < 0 || b >= n ) {
                faceValid = FALSE;
                break;
            }
            Vector3Dd p = positions.get(a);
            Vector3Dd q = positions.get(b);
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            if ( first ) {
                minimum = p;
                maximum = p;
                first = FALSE;
            }
            minimum = Vector3Dd(Math::min(minimum.x(), p.x()),
                Math::min(minimum.y(), p.y()), Math::min(minimum.z(), p.z()));
            maximum = Vector3Dd(Math::max(maximum.x(), p.x()),
                Math::max(maximum.y(), p.y()), Math::max(maximum.z(), p.z()));
        }
        valid = valid && faceValid;
        Vector3Dd normal(nx, ny, nz);
        double length = normal.length();
        faceNormals.add(faceValid && length > 0 && Double::isFinite(length) ?
            normal.multiply(1.0 / length) : Vector3Dd(0, 0, 0));
    }
}

int PolygonMesh::getVertexCount() const { return (int)positions.size(); }
int PolygonMesh::getFaceCount() const { return (int)faces.size(); }
Vector3Dd PolygonMesh::getPosition(int vertex) const { return positions.get(vertex); }
const ArrayList<int>& PolygonMesh::getFace(int face) const { return faces.get(face); }
BOOLEAN PolygonMesh::hasNormals() const { return normals.size() > 0; }
BOOLEAN PolygonMesh::hasColors() const { return colors.size() > 0; }
BOOLEAN PolygonMesh::hasUvs() const { return uvs.size() > 0; }
Vector3Dd PolygonMesh::getNormal(int vertex) const { return normals.get(vertex); }
ColorRgb PolygonMesh::getColor(int vertex) const { return colors.get(vertex); }
Vector2Dd PolygonMesh::getUv(int vertex) const { return uvs.get(vertex); }
BOOLEAN PolygonMesh::isConvex() const { return convex; }
BOOLEAN PolygonMesh::isSolid() const { return solid; }
double PolygonMesh::getCreaseAngle() const { return creaseAngle; }
BOOLEAN PolygonMesh::isValid() const { return valid; }

Geometry*
PolygonMesh::copyGeometry() const
{
    return new PolygonMesh(positions, faces, normals, colors, uvs, convex,
        solid, creaseAngle);
}

//= Faces ================================================================

BOOLEAN
PolygonMesh::containsPoint(int face, const Vector3Dd& p) const
{
    const ArrayList<int>& indexes = faces.get(face);
    Vector3Dd normal = faceNormals.get(face);
    // Coordinates on the plane most parallel to the face
    double ax = Math::abs(normal.x());
    double ay = Math::abs(normal.y());
    double az = Math::abs(normal.z());
    int dropped = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2;
    double px = dropped == 0 ? p.y() : p.x();
    double py = dropped == 2 ? p.y() : p.z();
    double tolerance = VSDK::EPSILON * (1.0 + Math::abs(px) + Math::abs(py));
    BOOLEAN inside = FALSE;
    long k = indexes.size();

    for ( long i = 0, j = k - 1; i < k; j = i++ ) {
        Vector3Dd a = positions.get(indexes.get(i));
        Vector3Dd b = positions.get(indexes.get(j));
        double xi = dropped == 0 ? a.y() : a.x();
        double yi = dropped == 2 ? a.y() : a.z();
        double xj = dropped == 0 ? b.y() : b.x();
        double yj = dropped == 2 ? b.y() : b.z();

        // On the edge: included, so neighbouring faces leave no gap
        double ex = xj - xi;
        double ey = yj - yi;
        double lengthSquared = ex * ex + ey * ey;
        double s = lengthSquared > 0 ? ((px - xi) * ex + (py - yi) * ey) / lengthSquared : 0;
        s = s < 0 ? 0 : s > 1 ? 1 : s;
        double dx = xi + s * ex - px;
        double dy = yi + s * ey - py;
        if ( dx * dx + dy * dy <= tolerance * tolerance ) {
            return TRUE;
        }
        if ( (yi > py) != (yj > py) && px < ex * (py - yi) / ey + xi ) {
            inside = !inside;
        }
    }
    return inside;
}

BOOLEAN
PolygonMesh::faceHit(int face, const Ray& ray, double minT, double maxT,
    double& t) const
{
    Vector3Dd normal = faceNormals.get(face);
    double denominator = normal.dotProduct(ray.getDirection());
    // A ray on the plane of the face does not cross it
    if ( denominator == 0 || (normal.x() == 0 && normal.y() == 0 && normal.z() == 0) ) {
        return FALSE;
    }
    Vector3Dd p0 = positions.get(faces.get(face).get(0));
    t = normal.dotProduct(p0.subtract(ray.getOrigin())) / denominator;
    if ( !(t >= minT && t <= maxT) ) {
        return FALSE;
    }
    return containsPoint(face, ray.getOrigin().add(ray.getDirection().multiply(t)));
}

void
PolygonMesh::meanValueWeights(int face, const Vector3Dd& p,
    ArrayList<double>& weights) const
{
    const ArrayList<int>& indexes = faces.get(face);
    Vector3Dd normal = faceNormals.get(face);
    int k = (int)indexes.size();
    ArrayList<Vector3Dd> s;
    ArrayList<double> r;
    ArrayList<double> area;
    ArrayList<double> dot;

    weights.clear();
    int i;
    for ( i = 0; i < k; i++ ) {
        weights.add(0.0);
        s.add(positions.get(indexes.get(i)).subtract(p));
        r.add(s.get(i).length());
    }
    for ( i = 0; i < k; i++ ) {
        if ( r.get(i) == 0 ) {
            weights.set(i, 1.0);
            return;
        }
    }
    for ( i = 0; i < k; i++ ) {
        int j = (i + 1) % k;
        area.add(s.get(i).crossProduct(s.get(j)).dotProduct(normal) / 2.0);
        dot.add(s.get(i).dotProduct(s.get(j)));
        // On the edge from vertex i to j: linear between both
        if ( area.get(i) == 0 && dot.get(i) < 0 ) {
            weights.set(i, r.get(j) / (r.get(i) + r.get(j)));
            weights.set(j, r.get(i) / (r.get(i) + r.get(j)));
            return;
        }
    }
    double total = 0;
    for ( i = 0; i < k; i++ ) {
        int previous = (i + k - 1) % k;
        int next = (i + 1) % k;
        double w = 0;
        if ( area.get(previous) != 0 ) {
            w += (r.get(previous) - dot.get(previous) / r.get(i)) / area.get(previous);
        }
        if ( area.get(i) != 0 ) {
            w += (r.get(next) - dot.get(i) / r.get(i)) / area.get(i);
        }
        weights.set(i, w);
        total += w;
    }
    for ( i = 0; i < k; i++ ) {
        weights.set(i, total != 0 ? weights.get(i) / total : 1.0 / k);
    }
}

void
PolygonMesh::fillDetail(const Ray& ray, double t, int face,
    BOOLEAN normalReversed, RayHit* hitRef) const
{
    if ( hitRef == NULL || !hitRef->needsAnySurfaceData() ) {
        return;
    }
    hitRef->beginDetailEvaluation();
    Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
    if ( hitRef->needsPoint() ) {
        hitRef->setPoint(p);
        hitRef->markDetailAvailable(RayHit::DETAIL_POINT);
    }
    ArrayList<double> weights;
    BOOLEAN interpolate = (hitRef->needsNormal() && hasNormals()) ||
        (hitRef->needsTextureCoordinates() && hasUvs());
    if ( interpolate ) {
        meanValueWeights(face, p, weights);
    }
    const ArrayList<int>& indexes = faces.get(face);
    if ( hitRef->needsNormal() ) {
        Vector3Dd normal = faceNormals.get(face);
        if ( hasNormals() ) {
            Vector3Dd sum(0, 0, 0);
            for ( long i = 0; i < indexes.size(); i++ ) {
                sum = sum.add(normals.get(indexes.get(i)).multiply(weights.get(i)));
            }
            normal = sum.length() > 0 ? sum.normalized() : normal;
        }
        if ( normal.length() > 0 && Double::isFinite(normal.length()) ) {
            hitRef->setNormal(normalReversed ? normal.multiply(-1) : normal);
            hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
        }
    }
    if ( hitRef->needsTextureCoordinates() && hasUvs() ) {
        double u = 0;
        double v = 0;
        for ( long i = 0; i < indexes.size(); i++ ) {
            u += uvs.get(indexes.get(i)).x() * weights.get(i);
            v += uvs.get(indexes.get(i)).y() * weights.get(i);
        }
        if ( Double::isFinite(u) && Double::isFinite(v) ) {
            hitRef->setU(u);
            hitRef->setV(v);
            hitRef->markDetailAvailable(RayHit::DETAIL_UV);
        }
    }
}

//= Ray queries ==========================================================

RayFirstHitStatus::Value
PolygonMesh::validateQuery(const Ray& ray, const RayCrossingQuery& query) const
{
    const Vector3Dd& p = ray.getOrigin();
    const Vector3Dd& d = ray.getDirection();
    if ( Double::isNaN(query.getMinT()) || Double::isNaN(query.getMaxT()) ||
         query.getMinT() > query.getMaxT() ||
         !Double::isFinite(query.getMinimumChordSquared()) ||
         query.getMinimumChordSquared() < 0 ||
         Double::isNaN(query.getMinimumExteriorApproach()) ||
         !Double::isFinite(p.x()) || !Double::isFinite(p.y()) ||
         !Double::isFinite(p.z()) || !Double::isFinite(d.x()) ||
         !Double::isFinite(d.y()) || !Double::isFinite(d.z()) ||
         (d.x() == 0 && d.y() == 0 && d.z() == 0) || !valid ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( query.getMinimumChordSquared() != 0 ||
         query.getMinimumExteriorApproach() != Double::NEGATIVE_INFINITY ) {
        return RayFirstHitStatus::Unsupported;
    }
    return RayFirstHitStatus::Hit;
}

BOOLEAN
PolygonMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    RayHit local;
    RayFirstHitStatus::Value status = queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, Double::POSITIVE_INFINITY),
        outHitRef != NULL ? outHitRef : &local);
    return status == RayFirstHitStatus::Hit;
}

void
PolygonMesh::doExtraInformation(const Ray& inRay, double inT,
    RayHit* outHitRef) const
{
    if ( outHitRef == NULL || !valid ) {
        return;
    }
    double t = 0;
    const int face = getFaceNear(inRay, inT, t);
    if ( face >= 0 ) {
        fillDetail(inRay, t, face, FALSE, outHitRef);
    }
}

int
PolygonMesh::getFaceNear(const Ray& ray, double nearT, double& t) const
{
    if ( !valid ) {
        return -1;
    }
    // The distance has gone through the placement of a body, with its rounding
    const double tolerance = VSDK::EPSILON * Math::max(1.0, Math::abs(nearT));
    int best = -1;
    double faceT = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( faceHit(face, ray, nearT - tolerance, nearT + tolerance, faceT) &&
             (best < 0 || Math::abs(faceT - nearT) < Math::abs(t - nearT)) ) {
            best = face;
            t = faceT;
        }
    }
    return best;
}

RayCrossingSupport::Value
PolygonMesh::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    RayFirstHitStatus::Value status = validateQuery(ray, query);
    if ( status == RayFirstHitStatus::Unsupported ) {
        return RayCrossingSupport::Unsupported;
    }
    if ( status != RayFirstHitStatus::Hit ) {
        return RayCrossingSupport::InvalidInput;
    }
    ArrayList<double> depths;
    ArrayList<int> hitFaces;
    double t = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( !faceHit(face, ray, query.getMinT(), query.getMaxT(), t) ) {
            continue;
        }
        if ( !Double::isFinite(t) ) {
            return RayCrossingSupport::Indeterminate;
        }
        long at = 0;
        while ( at < depths.size() && depths.get(at) <= t ) {
            at++;
        }
        depths.add(at, t);
        hitFaces.add(at, face);
    }
    for ( long i = 0; i < depths.size(); i++ ) {
        RayCrossing event(depths.get(i), this, RayCrossingKind::Unclassified);
        event.setSurfaceIndex(hitFaces.get(i));
        sink.crossing(event);
    }
    return RayCrossingSupport::Supported;
}

RayFirstHitStatus::Value
PolygonMesh::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* resultRef, RayBoundary* boundaryRef) const
{
    if ( resultRef != NULL ) {
        resultRef->clear();
    }
    if ( boundaryRef != NULL ) {
        *boundaryRef = RayBoundary();
    }
    RayFirstHitStatus::Value status = validateQuery(ray, query);
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    int best = -1;
    double bestT = 0;
    double t = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( faceHit(face, ray, query.getMinT(), query.getMaxT(), t) &&
             (best < 0 || t < bestT) ) {
            best = face;
            bestT = t;
        }
    }
    if ( best < 0 ) {
        return RayFirstHitStatus::Miss;
    }
    if ( !Double::isFinite(bestT) ) {
        return RayFirstHitStatus::Indeterminate;
    }
    if ( boundaryRef != NULL ) {
        *boundaryRef = RayBoundary(bestT, this, FALSE, best);
    }
    if ( resultRef != NULL ) {
        resultRef->setHitDistance(bestT);
        if ( resultRef->shouldStoreRay() ) {
            resultRef->setRay(ray.withT(bestT));
        }
        fillDetail(ray, bestT, best, FALSE, resultRef);
    }
    return RayFirstHitStatus::Hit;
}

RayFirstHitStatus::Value
PolygonMesh::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hitRef) const
{
    if ( hitRef != NULL ) {
        hitRef->clear();
    }
    if ( hitRef == NULL || boundary.getGeometry() != this ||
         boundary.getSurfaceIndex() < 0 || boundary.getSurfaceIndex() >= faces.size() ||
         !Double::isFinite(boundary.getT()) ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( boundary.getInstanceCount() != 0 ) {
        return RayFirstHitStatus::Unsupported;
    }
    RayFirstHitStatus::Value status = validateQuery(ray,
        RayCrossingQuery(boundary.getT(), boundary.getT()));
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    int face = (int)boundary.getSurfaceIndex();
    double t = 0;
    if ( !faceHit(face, ray, boundary.getT(), boundary.getT(), t) ) {
        return RayFirstHitStatus::Miss;
    }
    hitRef->setHitDistance(t);
    if ( hitRef->shouldStoreRay() ) {
        hitRef->setRay(ray.withT(t));
    }
    fillDetail(ray, t, face, boundary.isNormalReversed(), hitRef);
    return RayFirstHitStatus::Hit;
}

//= Bounds ===============================================================

void
PolygonMesh::getBounds(GeometryBounds& result) const
{
    if ( !valid ) {
        result.setIndeterminate();
    }
    else if ( faces.size() == 0 ) {
        result.setEmpty();
    }
    else if ( !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PolygonMesh::getMinMax() const
{
    /// OWN: returned to the caller.
    double* m = new double[6];
    m[0] = minimum.x();
    m[1] = minimum.y();
    m[2] = minimum.z();
    m[3] = maximum.x();
    m[4] = maximum.y();
    m[5] = maximum.z();
    return m;
}

//= Boundary representation ==============================================

BOOLEAN
PolygonMesh::closedPolygonMesh(ArrayList<Vector3Dd>& outPositions,
    ArrayList<ArrayList<int> >& outFaces) const
{
    long n = positions.size();
    HashMap<long, int> directed;

    long f;
    for ( f = 0; f < faces.size(); f++ ) {
        const ArrayList<int>& face = faces.get(f);
        for ( long i = 0; i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            // A repeated directed edge: two faces on one side, or a face
            // folded on itself
            if ( a == b || directed.containsKey(a * n + b) ) {
                return FALSE;
            }
            directed.put(a * n + b, (int)f);
        }
    }

    // The border: directed edges without their reverse
    ArrayList<BOOLEAN> onBorder;
    BOOLEAN closed = TRUE;
    long v;
    for ( v = 0; v < n; v++ ) {
        onBorder.add(FALSE);
    }
    for ( f = 0; f < faces.size(); f++ ) {
        const ArrayList<int>& face = faces.get(f);
        for ( long i = 0; i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            if ( !directed.containsKey(b * n + a) ) {
                onBorder.set(a, TRUE);
                onBorder.set(b, TRUE);
                closed = FALSE;
            }
        }
    }
    outPositions = positions;
    outFaces = faces;
    if ( closed ) {
        return TRUE;
    }

    // The back sheet: its own copy of the inner vertices, and a middle
    // vertex on each chord
    ArrayList<int> back;
    for ( v = 0; v < n; v++ ) {
        if ( onBorder.get(v) ) {
            back.add((int)v);
        }
        else {
            back.add((int)outPositions.size());
            outPositions.add(positions.get(v));
        }
    }
    HashMap<long, int> middles;
    for ( f = 0; f < faces.size(); f++ ) {
        const ArrayList<int>& face = faces.get(f);
        ArrayList<int> reversed;
        for ( long i = face.size() - 1; i >= 0; i-- ) {
            int a = face.get(i);
            int b = face.get((i + face.size() - 1) % face.size());
            reversed.add(back.get(a));
            BOOLEAN chord = onBorder.get(a) && onBorder.get(b) &&
                directed.containsKey(a * n + b) && directed.containsKey(b * n + a);
            if ( chord ) {
                long key = a < b ? a * n + b : b * n + a;
                if ( !middles.containsKey(key) ) {
                    middles.put(key, (int)outPositions.size());
                    outPositions.add(positions.get(a).add(positions.get(b)).multiply(0.5));
                }
                reversed.add(*middles.get(key));
            }
        }
        outFaces.add(reversed);
    }
    return TRUE;
}

PolyhedralBoundedSolid*
PolygonMesh::exportToPolyhedralBoundedSolid() const
{
    if ( !valid || faces.size() == 0 ) {
        return NULL;
    }
    ArrayList<Vector3Dd> meshPositions;
    ArrayList<ArrayList<int> > meshFaces;
    if ( !closedPolygonMesh(meshPositions, meshFaces) ) {
        return NULL;
    }
    /// OWN: new solid of `createFromPolygonMesh`; returned to the caller.
    PolyhedralBoundedSolid* result = NULL;
    try {
        result = PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(
            meshPositions, meshFaces);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IllegalArgumentException& ) {
        result = NULL;
    }
    catch ( const IllegalStateException& ) {
        result = NULL;
    }
#endif
    return result;
}

const Class PolygonMesh::CLASS = { "PolygonMesh", &Surface::CLASS };

const Class *
PolygonMesh::getClass() const
{
    return &CLASS;
}
