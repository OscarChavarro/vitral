#include "java/lang/String.h"
#include "java/util/TreeMap.txx"
#include <cmath>
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/SpherePolyhedralCache.h"

namespace {
    /// Maximum number of entries kept; when reached, the cache is emptied
    const std::size_t MAX_CACHED_ENTRIES = 256;
    /// Relative distance to a pole under which a vertex is taken as a pole
    const double POLE_TOLERANCE = 1.0e-9;

    java::ReentrantLock& cacheLock()
    {
        static java::ReentrantLock lock;
        return lock;
    }

    java::TreeMap<java::String, SpherePolyhedralCache::Entry*>& entries()
    {
        static java::TreeMap<java::String, SpherePolyhedralCache::Entry*> map;
        return map;
    }

    void releaseAll(java::TreeMap<java::String, SpherePolyhedralCache::Entry*>& map)
    {
        java::ArrayList<SpherePolyhedralCache::Entry* > mapValues = map.values();
        for (long i = 0; i < mapValues.size(); i++) {
            delete mapValues.get(i);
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
    void makeContinuous(double thetaRef[3], const bool poleRef[3])
    {
        double min = 1.0e300;
        double max = -1.0e300;

        for (int k = 0; k < 3; k++) {
            if (!poleRef[k]) {
                min = std::fmin(min, thetaRef[k]);
                max = std::fmax(max, thetaRef[k]);
            }
        }
        if (max - min > M_PI) {
            for (int k = 0; k < 3; k++) {
                if (!poleRef[k] && thetaRef[k] < M_PI) {
                    thetaRef[k] += 2 * M_PI;
                }
            }
        }

        double sum = 0;
        int count = 0;

        for (int k = 0; k < 3; k++) {
            if (!poleRef[k]) {
                sum += thetaRef[k];
                count++;
            }
        }
        for (int k = 0; k < 3; k++) {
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
    java::ArrayList<Vector3Dd> collectTriangles(PolyhedralBoundedSolid* solidRef)
    {
        java::ArrayList<Vector3Dd> triangles;
        CircularArrayList<_PolyhedralBoundedSolidFace*>& faces = solidRef->getPolygonsList();

        for (long int f = 0; f < faces.size(); f++) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = faces.get(f);

            if (faceRef == nullptr || faceRef->getBoundariesList().size() < 1) {
                continue;
            }
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(0);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef =
                loopRef != nullptr ? loopRef->getBoundaryStartHalfEdge() : nullptr;
            java::ArrayList<Vector3Dd> polygon;

            if (startRef == nullptr) {
                continue;
            }
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
            /// function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
            do {
                polygon.add(heRef->getStartingVertex()->getPosition());
                heRef = heRef->next();
            } while (heRef != startRef && heRef != nullptr);

            for (std::size_t i = 1; i + 1 < static_cast<std::size_t>(polygon.size()); i++) {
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

    void put(java::ArrayList<float>& array, std::size_t index, const Vector3Dd& v)
    {
        array.get(3 * index) = (float)v.x();
        array.get(3 * index + 1) = (float)v.y();
        array.get(3 * index + 2) = (float)v.z();
    }
}

SpherePolyhedralCache::Entry::Entry(double radius, int meridians, int parallels,
    PolyhedralBoundedSolid* solid, const java::ArrayList<float>& positions,
    const java::ArrayList<float>& normals, const java::ArrayList<float>& uvs,
    const java::ArrayList<float>& tangents, const java::ArrayList<float>& biNormals)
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
const java::ArrayList<float>& SpherePolyhedralCache::Entry::getPositions() const { return positions; }
const java::ArrayList<float>& SpherePolyhedralCache::Entry::getNormals() const { return normals; }
const java::ArrayList<float>& SpherePolyhedralCache::Entry::getUvs() const { return uvs; }
const java::ArrayList<float>& SpherePolyhedralCache::Entry::getTangents() const { return tangents; }
const java::ArrayList<float>& SpherePolyhedralCache::Entry::getBiNormals() const { return biNormals; }

const SpherePolyhedralCache::Entry* SpherePolyhedralCache::obtain(
    const Sphere* sphereRef, int meridians, int parallels)
{
    ReentrantLockGuard guard(cacheLock());
    java::TreeMap<java::String, Entry*>& map = entries();
    java::String key = java::String::format("%f", sphereRef->getRadius()) + "/" +
        java::String::valueOf(meridians) + "/" + java::String::valueOf(parallels);
    /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
    Entry** itRef = map.get(key);

    if (itRef != nullptr) {
        return (*itRef);
    }
    /// OWN: handed to `entries`.
    Entry* entry = build(sphereRef, meridians, parallels);
    if (static_cast<size_t>(map.size()) >= MAX_CACHED_ENTRIES) {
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
    java::ArrayList<Vector3Dd> triangles = collectTriangles(solid);
    std::size_t vertexCount = triangles.size();
    double radius = sphereRef->getRadius();
    // The attributes are filled before the entry is made, so the entry
    // has no setters
    java::ArrayList<float> positions;
    java::ArrayList<float> normals;
    java::ArrayList<float> uvs;
    java::ArrayList<float> tangents;
    java::ArrayList<float> biNormals;

    positions = java::Collections::nCopies<float>(vertexCount * 3, 0.0f);
    normals = java::Collections::nCopies<float>(vertexCount * 3, 0.0f);
    uvs = java::Collections::nCopies<float>(vertexCount * 2, 0.0f);
    tangents = java::Collections::nCopies<float>(vertexCount * 3, 0.0f);
    biNormals = java::Collections::nCopies<float>(vertexCount * 3, 0.0f);

    for (std::size_t t = 0; t + 2 < vertexCount; t += 3) {
        double theta[3];
        double phi[3];
        bool pole[3];

        for (int k = 0; k < 3; k++) {
            const Vector3Dd& p = triangles.get(t + k);
            double z = radius > 0 ? p.z() / radius : 0;

            phi[k] = std::asin(std::fmax(-1.0, std::fmin(1.0, z)));
            pole[k] = std::fabs(std::fabs(z) - 1.0) < POLE_TOLERANCE;
            theta[k] = std::atan2(-p.y(), p.x());
            if (theta[k] < 0) {
                theta[k] += 2 * M_PI;
            }
        }
        makeContinuous(theta, pole);

        for (int k = 0; k < 3; k++) {
            std::size_t i = t + k;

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
