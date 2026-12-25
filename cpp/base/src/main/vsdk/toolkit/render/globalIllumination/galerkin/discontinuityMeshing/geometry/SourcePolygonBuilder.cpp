#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"

double
SourcePolygonBuilder::toleranceOf(const PatchMesh *aRef, const PatchMesh *bRef) {
    const double size = java::Math::sqrt(aRef->getFace().getArea() + bRef->getFace().getArea());
    return RELATIVE_TOLERANCE * size;
}

bool
SourcePolygonBuilder::samePoint(const Vector3Dd &a, const Vector3Dd &b, double tolerance) {
    return a.distance(b) <= tolerance;
}

bool
SourcePolygonBuilder::mergeable(const PatchMesh *aRef, const PatchMesh *bRef) {
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *pRef = &aRef->getFace();
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *qRef = &bRef->getFace();
    if ( aRef->getMaterialId() != bRef->getMaterialId() ) {
        return false;
    }
    const double tolerance = toleranceOf(aRef, bRef);
    if ( pRef->getNormal().dotProduct(qRef->getNormal()) < 1.0 - COLLINEAR_SINE ) {
        return false;
    }
    for ( int i = 0; i < qRef->getNumberOfVertices(); i++ ) {
        const double distance = pRef->getNormal().dotProduct(qRef->getPosition(i)) + pRef->getPlaneConstant();
        if ( java::Math::abs(distance) > tolerance ) {
            return false;
        }
    }
    // A shared edge: two consecutive vertices of p on two vertices of q
    int shared = 0;
    for ( int i = 0; i < pRef->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < qRef->getNumberOfVertices(); j++ ) {
            if ( samePoint(pRef->getPosition(i), qRef->getPosition(j), tolerance) ) {
                shared++;
            }
        }
    }
    return shared >= 2;
}

/**
Same material and a shared vertex
*/
bool
SourcePolygonBuilder::touching(const PatchMesh *aRef, const PatchMesh *bRef) {
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *pRef = &aRef->getFace();
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *qRef = &bRef->getFace();
    if ( aRef->getMaterialId() != bRef->getMaterialId() ) {
        return false;
    }
    const double tolerance = toleranceOf(aRef, bRef);
    for ( int i = 0; i < pRef->getNumberOfVertices(); i++ ) {
        for ( int j = 0; j < qRef->getNumberOfVertices(); j++ ) {
            if ( samePoint(pRef->getPosition(i), qRef->getPosition(j), tolerance) ) {
                return true;
            }
        }
    }
    return false;
}

int
SourcePolygonBuilder::findRoot(java::ArrayList<int> *parentRef, int i) {
    while ( parentRef->get(i) != i ) {
        parentRef->set(i, parentRef->get(parentRef->get(i)));
        i = parentRef->get(i);
    }
    return i;
}

bool
SourcePolygonBuilder::buildBoundary(
    const java::ArrayList<PatchMesh *> &members,
    java::ArrayList<Vector3Dd> *verticesRef,
    java::ArrayList<int> *loopStartsRef)
{
    const double tolerance = toleranceOf(members.get(0), members.get(0));
    java::ArrayList<Vector3Dd> edgeStart;
    java::ArrayList<Vector3Dd> edgeEnd;
    for ( long m = 0; m < members.size(); m++ ) {
        /// BORROW: `getFace`; valid in this function; never deleted here.
        const PlanarFace *patchRef = &members.get(m)->getFace();
        const int n = patchRef->getNumberOfVertices();
        for ( int i = 0; i < n; i++ ) {
            edgeStart.add(patchRef->getPosition(i));
            edgeEnd.add(patchRef->getPosition((i + 1) % n));
        }
    }
    const long numberOfEdges = edgeStart.size();
    java::ArrayList<int> used;
    for ( long e = 0; e < numberOfEdges; e++ ) {
        used.add(0);
    }
    // Cancel the shared edges
    for ( long e = 0; e < numberOfEdges; e++ ) {
        for ( long f = e + 1; f < numberOfEdges && used.get(e) == 0; f++ ) {
            if ( used.get(f) == 0
              && samePoint(edgeStart.get(e), edgeEnd.get(f), tolerance)
              && samePoint(edgeEnd.get(e), edgeStart.get(f), tolerance) ) {
                used.set(e, 1);
                used.set(f, 1);
            }
        }
    }
    // Chain the boundary edges into loops
    java::ArrayList<Vector3Dd> loop;
    for ( long e = 0; e < numberOfEdges; e++ ) {
        if ( used.get(e) != 0 ) {
            continue;
        }
        loop.clear();
        long current = e;
        while ( true ) {
            used.set(current, 1);
            loop.add(edgeStart.get(current));
            if ( samePoint(edgeEnd.get(current), loop.get(0), tolerance) ) {
                break;
            }
            long next = -1;
            for ( long f = 0; f < numberOfEdges && next < 0; f++ ) {
                if ( used.get(f) == 0 && samePoint(edgeStart.get(f), edgeEnd.get(current), tolerance) ) {
                    next = f;
                }
            }
            if ( next < 0 ) {
                return false;
            }
            current = next;
        }
        // Without the collinear vertices
        const long n = loop.size();
        const int start = static_cast<int>(verticesRef->size());
        for ( long i = 0; i < n; i++ ) {
            const Vector3Dd &previous = loop.get((i + n - 1) % n);
            const Vector3Dd &vertex = loop.get(i);
            const Vector3Dd &next = loop.get((i + 1) % n);
            const Vector3Dd in = vertex.subtract(previous);
            const Vector3Dd out = next.subtract(vertex);
            if ( in.crossProduct(out).length() > COLLINEAR_SINE * in.length() * out.length() ) {
                verticesRef->add(vertex);
            }
        }
        if ( static_cast<int>(verticesRef->size()) - start < 3 ) {
            return false;
        }
        loopStartsRef->add(start);
    }
    return loopStartsRef->size() > 0;
}

void
SourcePolygonBuilder::addPolygon(
    const java::ArrayList<PatchMesh *> &members,
    int level,
    java::ArrayList<SourcePolygon *> *sourcesRef)
{
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<int> loopStarts;
    java::ArrayList<int> memberIndices;
    for ( long m = 0; m < members.size(); m++ ) {
        memberIndices.add(members.get(m)->getIndex());
    }
    /// BORROW: `getFace`; valid in this function; never deleted here.
    const PlanarFace *firstRef = &members.get(0)->getFace();
    if ( !buildBoundary(members, &vertices, &loopStarts) ) {
        if ( members.size() > 1 ) {
            for ( long m = 0; m < members.size(); m++ ) {
                java::ArrayList<PatchMesh *> single;
                single.add(members.get(m));
                addPolygon(single, level, sourcesRef);
            }
            return;
        }
        // A single patch: its own vertices
        vertices.clear();
        loopStarts.clear();
        loopStarts.add(0);
        for ( int i = 0; i < firstRef->getNumberOfVertices(); i++ ) {
            vertices.add(firstRef->getPosition(i));
        }
    }
    const int index = static_cast<int>(sourcesRef->size());
    sourcesRef->add(new SourcePolygon(
        index, level, firstRef->getNormal(), firstRef->getPlaneConstant(), vertices, loopStarts, memberIndices));
    for ( long m = 0; m < members.size(); m++ ) {
        members.get(m)->setSourcePolygonIndex(index);
    }
}

void
SourcePolygonBuilder::build(
    const java::ArrayList<PatchMesh *> *meshesRef,
    int maximumLevel,
    java::ArrayList<SourcePolygon *> *sourcesRef)
{
    for ( int level = 1; level <= maximumLevel; level++ ) {
        java::ArrayList<PatchMesh *> candidates;
        for ( long i = 0; i < meshesRef->size(); i++ ) {
            if ( meshesRef->get(i)->getSourceLevel() == level ) {
                candidates.add(meshesRef->get(i));
            }
        }
        const long n = candidates.size();
        java::ArrayList<int> parent;
        for ( long i = 0; i < n; i++ ) {
            parent.add(static_cast<int>(i));
        }
        for ( long i = 0; i < n; i++ ) {
            for ( long j = i + 1; j < n; j++ ) {
                if ( mergeable(candidates.get(i), candidates.get(j)) ) {
                    const int a = findRoot(&parent, static_cast<int>(i));
                    const int b = findRoot(&parent, static_cast<int>(j));
                    if ( a != b ) {
                        parent.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        // Luminaires of the emitters, and the number of polygons (groups) of each
        java::ArrayList<int> luminaire;
        java::ArrayList<int> polygonsOfLuminaire;
        for ( long i = 0; i < n; i++ ) {
            luminaire.add(static_cast<int>(i));
            polygonsOfLuminaire.add(0);
        }
        if ( level == 1 ) {
            for ( long i = 0; i < n; i++ ) {
                for ( long j = i + 1; j < n; j++ ) {
                    const int a = findRoot(&luminaire, static_cast<int>(i));
                    const int b = findRoot(&luminaire, static_cast<int>(j));
                    if ( a != b && touching(candidates.get(i), candidates.get(j)) ) {
                        luminaire.set(a < b ? b : a, a < b ? a : b);
                    }
                }
            }
        }
        for ( long i = 0; i < n; i++ ) {
            if ( findRoot(&parent, static_cast<int>(i)) == i ) {
                const int root = findRoot(&luminaire, static_cast<int>(i));
                polygonsOfLuminaire.set(root, polygonsOfLuminaire.get(root) + 1);
            }
        }
        // Groups in the order of their first member
        for ( long i = 0; i < n; i++ ) {
            if ( findRoot(&parent, static_cast<int>(i)) != i
              || polygonsOfLuminaire.get(findRoot(&luminaire, static_cast<int>(i))) > MAXIMUM_POLYGONS_PER_LUMINAIRE ) {
                continue;
            }
            java::ArrayList<PatchMesh *> members;
            for ( long j = i; j < n; j++ ) {
                if ( findRoot(&parent, static_cast<int>(j)) == i ) {
                    members.add(candidates.get(j));
                }
            }
            addPolygon(members, level, sourcesRef);
        }
    }
}
