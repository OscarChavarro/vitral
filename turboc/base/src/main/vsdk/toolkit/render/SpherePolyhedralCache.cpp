#ifndef __TURBOC__

#include <stddef.h>
#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/TreeMap.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/SpherePolyhedralCache.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

/// Maximum number of entries kept; when reached, the cache is emptied
static const long MAX_CACHED_ENTRIES = 256;
/// Relative distance to a pole under which a vertex is taken as a pole
static const double POLE_TOLERANCE = 1.0e-9;

static ReentrantLock& cacheLock()
{
    static ReentrantLock lock;
    return lock;
}

static TreeMap<String, SpherePolyhedralCache::Entry*>& entries()
{
    static TreeMap<String, SpherePolyhedralCache::Entry*> map;
    return map;
}

static void releaseAll(TreeMap<String, SpherePolyhedralCache::Entry*>& map)
{
    ArrayList<SpherePolyhedralCache::Entry*> values = map.values();
    for (long i = 0; i < values.size(); i++) {
        delete values.get(i);
    }
    map.clear();
}

/**
Makes the angles of the corners of a triangle continuous across the seam
(a triangle whose angles span more than half a turn crosses it, so the
small ones are taken one turn further), and gives the poles the mean
angle of the other corners.
*/
/// BORROW: `thetaRef`, `poleRef`: valid during the call; never deleted here.
static void makeContinuous(double thetaRef[3], const BOOLEAN poleRef[3])
{
    double min = 1.0e300;
    double max = -1.0e300;

    int k;
    for (k = 0; k < 3; k++) {
        if (!poleRef[k]) {
            min = Cpp98Support::fmin(min, thetaRef[k]);
            max = Cpp98Support::fmax(max, thetaRef[k]);
        }
    }
    if (max - min > M_PI) {
        for (k = 0; k < 3; k++) {
            if (!poleRef[k] && thetaRef[k] < M_PI) {
                thetaRef[k] += 2 * M_PI;
            }
        }
    }

    double sum = 0;
    int count = 0;

    for (k = 0; k < 3; k++) {
        if (!poleRef[k]) {
            sum += thetaRef[k];
            count++;
        }
    }
    for (k = 0; k < 3; k++) {
        if (poleRef[k]) {
            thetaRef[k] = count > 0 ? sum / count : 0;
        }
    }
}

/**
@return the vertices of the faces of the solid as triangles (a fan per
face, from its outer loop), three consecutive per triangle, each one
counterclockwise seen from outside the sphere
*/
/// BORROW: `solidRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd> collectTriangles(PolyhedralBoundedSolid* solidRef)
{
    ArrayList<Vector3Dd> triangles;
    CircularArrayList<_PolyhedralBoundedSolidFace*>& faces = solidRef->getPolygonsList();

    for (long int f = 0; f < faces.size(); f++) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = faces.get(f);

        if (faceRef == NULL || faceRef->getBoundariesList().size() < 1) {
            continue;
        }
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(0);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef =
            loopRef != NULL ? loopRef->getBoundaryStartHalfEdge() : NULL;
        ArrayList<Vector3Dd> polygon;

        if (startRef == NULL) {
            continue;
        }
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
        do {
            polygon.add(heRef->getStartingVertex()->getPosition());
            heRef = heRef->next();
        } while (heRef != startRef && heRef != NULL);

        for (long i = 1; i + 1 < polygon.size(); i++) {
            const Vector3Dd& a = polygon.get(0);
            const Vector3Dd& b = polygon.get(i);
            const Vector3Dd& c = polygon.get(i + 1);
            Vector3Dd normal = b.subtract(a).crossProduct(c.subtract(a));
            Vector3Dd center = a.add(b).add(c);

            triangles.add(a);
            if (normal.dotProduct(center) >= 0) {
                triangles.add(b);
                triangles.add(c);
            }
            else {
                triangles.add(c);
                triangles.add(b);
            }
        }
    }
    return triangles;
}

/**
Sets the size of the array to `size` zeros.
*/
static void fill(ArrayList<float>& array, long size)
{
    array.clear();
    array.ensureCapacity(size);
    for (long i = 0; i < size; i++) {
        array.add(0.0f);
    }
}

static void put(ArrayList<float>& array, long index, const Vector3Dd& v)
{
    array.get(3 * index) = (float)v.x();
    array.get(3 * index + 1) = (float)v.y();
    array.get(3 * index + 2) = (float)v.z();
}

SpherePolyhedralCache::Entry::Entry(double radius, int meridians, int parallels,
    PolyhedralBoundedSolid* solid, const ArrayList<float>& positions,
    const ArrayList<float>& normals, const ArrayList<float>& uvs,
    const ArrayList<float>& tangents, const ArrayList<float>& biNormals)
    : radius(radius), meridians(meridians), parallels(parallels), solid(solid),
      positions(positions), normals(normals), uvs(uvs), tangents(tangents),
      biNormals(biNormals)
{
}

SpherePolyhedralCache::Entry::~Entry()
{
    delete solid;
}

double SpherePolyhedralCache::Entry::getRadius() const { return radius; }
int SpherePolyhedralCache::Entry::getMeridians() const { return meridians; }
int SpherePolyhedralCache::Entry::getParallels() const { return parallels; }
PolyhedralBoundedSolid* SpherePolyhedralCache::Entry::getSolid() const { return solid; }
int SpherePolyhedralCache::Entry::getVertexCount() const { return (int)(positions.size() / 3); }
const ArrayList<float>& SpherePolyhedralCache::Entry::getPositions() const { return positions; }
const ArrayList<float>& SpherePolyhedralCache::Entry::getNormals() const { return normals; }
const ArrayList<float>& SpherePolyhedralCache::Entry::getUvs() const { return uvs; }
const ArrayList<float>& SpherePolyhedralCache::Entry::getTangents() const { return tangents; }
const ArrayList<float>& SpherePolyhedralCache::Entry::getBiNormals() const { return biNormals; }

const SpherePolyhedralCache::Entry* SpherePolyhedralCache::obtain(
    const Sphere* sphereRef, int meridians, int parallels)
{
    ReentrantLockGuard guard(cacheLock());
    TreeMap<String, Entry*>& map = entries();
    String key = Cpp98Support::toString(sphereRef->getRadius()) + "/" +
        Cpp98Support::toString(meridians) + "/" + Cpp98Support::toString(parallels);
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    Entry** knownRef = map.get(key);

    if (knownRef != NULL) {
        return *knownRef;
    }
    /// OWN: handed to `entries`.
    Entry* entry = build(sphereRef, meridians, parallels);
    if (map.size() >= MAX_CACHED_ENTRIES) {
        releaseAll(map);
    }
    map.put(key, entry);
    return entry;
}

void SpherePolyhedralCache::clear()
{
    ReentrantLockGuard guard(cacheLock());
    releaseAll(entries());
}

SpherePolyhedralCache::Entry* SpherePolyhedralCache::build(
    const Sphere* sphereRef, int meridians, int parallels)
{
    // The parametric evaluators of Sphere are not const qualified
    Sphere parametric(sphereRef->getRadius());
    /// OWN: handed to `solid`.
    PolyhedralBoundedSolid* solid =
        parametric.exportToPolyhedralBoundedSolid(meridians, parallels);
    ArrayList<Vector3Dd> triangles = collectTriangles(solid);
    long vertexCount = triangles.size();
    double radius = sphereRef->getRadius();
    // The attributes are filled before the entry is made, so the entry
    // has no setters
    ArrayList<float> positions;
    ArrayList<float> normals;
    ArrayList<float> uvs;
    ArrayList<float> tangents;
    ArrayList<float> biNormals;

    fill(positions, vertexCount * 3);
    fill(normals, vertexCount * 3);
    fill(uvs, vertexCount * 2);
    fill(tangents, vertexCount * 3);
    fill(biNormals, vertexCount * 3);

    for (long t = 0; t + 2 < vertexCount; t += 3) {
        double theta[3];
        double phi[3];
        BOOLEAN pole[3];

        int k;
        for (k = 0; k < 3; k++) {
            const Vector3Dd& p = triangles.get(t + k);
            double z = radius > 0 ? p.z() / radius : 0;

            phi[k] = asin(Cpp98Support::fmax(-1.0, Cpp98Support::fmin(1.0, z)));
            pole[k] = fabs(fabs(z) - 1.0) < POLE_TOLERANCE;
            theta[k] = atan2(-p.y(), p.x());
            if (theta[k] < 0) {
                theta[k] += 2 * M_PI;
            }
        }
        makeContinuous(theta, pole);

        for (k = 0; k < 3; k++) {
            long i = t + k;

            put(positions, i, triangles.get(i));
            put(normals, i, parametric.sphereNormal(theta[k], phi[k]));
            put(tangents, i, parametric.sphereTangent(theta[k], phi[k]));
            put(biNormals, i, parametric.sphereBinormal(theta[k], phi[k]));
            uvs.get(2 * i) = (float)(1.0 - theta[k] / (2 * M_PI));
            uvs.get(2 * i + 1) = (float)((phi[k] + M_PI / 2) / M_PI);
        }
    }
    return new Entry(radius, meridians, parallels, solid, positions, normals,
        uvs, tangents, biNormals);
}

#endif
