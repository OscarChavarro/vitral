#ifndef __SPATIAL_INDEX_TEST_SCENES__
#define __SPATIAL_INDEX_TEST_SCENES__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.h"

// Scenes, rays and workers shared by the tests of the spatial indexes.

// Deterministic generator, so that every run builds the same scene and rays
// C++ port note: an unsigned long reduced to 32 bits, as the 32 bit unsigned
// int of the cpp port (16 bits on Turbo C++, 64 on LP64 hosts)
class Sequence {
  private:
    unsigned long state;

  public:
    explicit Sequence(const unsigned long seed) : state(seed & 0xFFFFFFFFUL) {}

    double next()
    {
        state = (state * 1664525UL + 1013904223UL) & 0xFFFFFFFFUL;
        return (double)(state >> 8) / (double)(1UL << 24);
    }
};

// A scene of single precision triangles with padded boxes, as an RPK scene
// gives its faces to the index
class Scene {
  private:
    ArrayList<PlanarFace> faces;
    ArrayList<double> boxes;

  public:
    // C++ port note: declared, so that `const Scene scene;` is valid C++98
    Scene() : faces(), boxes() {}

    void add(const Vector3Dd &a, const Vector3Dd &b, const Vector3Dd &c)
    {
        // C++ port note: arrays filled one by one, without aggregate
        // initializers of non constant values (Turbo C++ 3.0)
        Vector3Dd p[3];
        p[0] = a;
        p[1] = b;
        p[2] = c;
        faces.add(PlanarFace(3, p));
        const double padding = 1e-4;
        const Vector3Dd *v[3];
        v[0] = &a;
        v[1] = &b;
        v[2] = &c;
        double lo[3] = {1e30, 1e30, 1e30};
        double hi[3] = {-1e30, -1e30, -1e30};
        int k;
        for ( int i = 0; i < 3; i++ ) {
            double q[3];
            q[0] = v[i]->x();
            q[1] = v[i]->y();
            q[2] = v[i]->z();
            for ( k = 0; k < 3; k++ ) {
                lo[k] = q[k] < lo[k] ? q[k] : lo[k];
                hi[k] = q[k] > hi[k] ? q[k] : hi[k];
            }
        }
        for ( k = 0; k < 3; k++ ) {
            boxes.add(lo[k] - padding);
        }
        for ( k = 0; k < 3; k++ ) {
            boxes.add(hi[k] + padding);
        }
    }

    const PlanarFace &face(const int i) const
    {
        return faces.get(i);
    }

    int size() const
    {
        return (int)faces.size();
    }

    const ArrayList<double> &getBoxes() const
    {
        return boxes;
    }
};

inline Scene
randomTriangles(const int count, const unsigned long seed)
{
    Scene scene;
    Sequence s(seed);
    for ( int i = 0; i < count; i++ ) {
        // C++ port note: one draw per statement, from left to right (the
        // cpp port draws them in the arguments of one constructor, in an
        // order the language leaves unspecified)
        const double cx = (double)(10.0 * s.next());
        const double cy = (double)(10.0 * s.next());
        const double cz = (double)(10.0 * s.next());
        const Vector3Dd a(cx, cy, cz);
        const double bx = cx + (double)(s.next());
        const double by = cy + (double)(0.2 * s.next());
        const double bz = cz + (double)(0.5 * s.next());
        const Vector3Dd b(bx, by, bz);
        const double ccx = cx + (double)(0.3 * s.next());
        const double ccy = cy + (double)(s.next());
        const double ccz = cz + (double)(0.4 * s.next());
        const Vector3Dd c(ccx, ccy, ccz);
        scene.add(a, b, c);
    }
    return scene;
}

// The exact test of the caller: PlanarFace::rayHit on the single precision
// ray, both sides accepted, with an optional excluded face and the lowest id
// winning ties, as brute force
class FaceRayTest : public PrimitiveRayTest {
  private:
    const Scene &scene;
    const Vector3Dd origin;
    const Vector3Dd direction;
    const int excluded;
    int acceptedPrimitive;

  public:
    FaceRayTest(const Scene &inScene, const Vector3Dd &inOrigin, const Vector3Dd &inDirection, const int inExcluded) :
        scene(inScene), origin(inOrigin), direction(inDirection), excluded(inExcluded), acceptedPrimitive(-1)
    {
    }

    virtual BOOLEAN test(const int primitive, const double minimumT, const double maximumT, double *hitT)
    {
        if ( primitive == excluded ) {
            return FALSE;
        }
        PlanarFace::RayHit hit;
        if ( !scene.face(primitive).rayHit(origin, direction, TRUE, TRUE,
                (double)minimumT, (double)maximumT, &hit) ) {
            return FALSE;
        }
        const double t = hit.getDistance();
        if ( t == maximumT && acceptedPrimitive >= 0 && primitive > acceptedPrimitive ) {
            return FALSE;
        }
        acceptedPrimitive = primitive;
        *hitT = t;
        return TRUE;
    }
};

inline Ray
affineRay(const Vector3Dd &origin, const Vector3Dd &direction)
{
    return Ray::fromAffine(Vector3Dd(origin.x(), origin.y(), origin.z()),
        Vector3Dd(direction.x(), direction.y(), direction.z()));
}

struct Answer {
    BOOLEAN hit;
    int primitive;
    double parameter;
};

inline Answer
ask(const SpatialIndex &index, const Scene &scene, const Vector3Dd &origin, const Vector3Dd &direction,
    const double minimumT, const double maximumT, const SpatialQueryMode::Value mode,
    SpatialIndexWorkspace &workspace, const int excluded = -1)
{
    FaceRayTest test(scene, origin, direction, excluded);
    const SpatialQueryResult result = index.query(affineRay(origin, direction), minimumT, maximumT, mode, test, workspace);
    Answer answer;
    answer.hit = result.hasHit();
    answer.primitive = result.getPrimitive();
    answer.parameter = result.hasHit() ? result.getParameter() : 0.0;
    return answer;
}

inline void
randomRay(Sequence &s, Vector3Dd *origin, Vector3Dd *direction)
{
    // C++ port note: one draw per statement (see randomTriangles)
    const double ox = (double)(-2.0 + 14.0 * s.next());
    const double oy = (double)(-2.0 + 14.0 * s.next());
    const double oz = (double)(-2.0 + 14.0 * s.next());
    *origin = Vector3Dd(ox, oy, oz);
    // Not normalized: the index works with the affine parameter of the test
    const double dx = (double)(-1.0 + 2.0 * s.next());
    const double dy = (double)(-1.0 + 2.0 * s.next());
    const double dz = (double)(-1.0 + 2.0 * s.next());
    *direction = Vector3Dd(dx, dy, dz);
}

// Union of the boxes of primitives first .. last
inline void
unionBox(const Scene &scene, const int first, const int last, double *box)
{
    int k;
    for ( k = 0; k < 3; k++ ) {
        box[k] = 1e30;
        box[3 + k] = -1e30;
    }
    for ( int i = first; i <= last; i++ ) {
        for ( k = 0; k < 3; k++ ) {
            const double lo = scene.getBoxes().get(6L * i + k);
            const double hi = scene.getBoxes().get(6L * i + 3 + k);
            box[k] = lo < box[k] ? lo : box[k];
            box[3 + k] = hi > box[3 + k] ? hi : box[3 + k];
        }
    }
}

// A scene of small clusters of triangles (as the objects of an RPK scene),
// the cluster sizes cycling through 1 .. 8 and 15, plus a few large
// triangles; and the group tree a grid is built from: the root holds one
// group per cluster, then the large triangles as primitives of their own
class ClusteredScene {
  private:
    Scene scene;
    SpatialGroupTree *tree;

    // C++ port note: not copyable (deleted in the cpp port): declared and
    // not defined
    ClusteredScene(const ClusteredScene &);
    ClusteredScene &operator=(const ClusteredScene &);

  public:
    explicit ClusteredScene(const unsigned long seed) : scene(), tree(NULL)
    {
        Sequence s(seed);
        ArrayList<int> clusterFirst;
        int i;
        for ( int c = 0; c < 60; c++ ) {
            const int count = c % 9 == 8 ? 15 : 1 + c % 8;
            clusterFirst.add(scene.size());
            const double cx = 10.0 * s.next();
            const double cy = 10.0 * s.next();
            const double cz = 10.0 * s.next();
            for ( i = 0; i < count; i++ ) {
                const double x = (double)(cx + 0.4 * s.next());
                const double y = (double)(cy + 0.4 * s.next());
                const double z = (double)(cz + 0.4 * s.next());
                // C++ port note: one draw per statement (see randomTriangles)
                const double bx = x + (double)(0.2 * s.next());
                const double by = y + (double)(0.05 * s.next());
                const double bz = z + (double)(0.1 * s.next());
                const double ccx = x + (double)(0.05 * s.next());
                const double ccy = y + (double)(0.2 * s.next());
                const double ccz = z + (double)(0.1 * s.next());
                scene.add(Vector3Dd(x, y, z), Vector3Dd(bx, by, bz), Vector3Dd(ccx, ccy, ccz));
            }
        }
        clusterFirst.add(scene.size());
        const int firstLarge = scene.size();
        for ( i = 0; i < 6; i++ ) {
            const double z = (double)(10.0 * s.next());
            scene.add(Vector3Dd(-1.0, -1.0, z), Vector3Dd(11.0, -1.0, z + 0.5), Vector3Dd(5.0, 11.0, z - 0.5));
        }

        double box[6];
        unionBox(scene, 0, scene.size() - 1, box);
        tree = new SpatialGroupTree(scene.getBoxes(), box);
        for ( long int g = 0; g + 1 < clusterFirst.size(); g++ ) {
            unionBox(scene, clusterFirst.get(g), clusterFirst.get(g + 1) - 1, box);
            const int group = tree->addGroup(0, box);
            for ( i = clusterFirst.get(g); i < clusterFirst.get(g + 1); i++ ) {
                tree->addPrimitive(group, i);
            }
        }
        for ( i = firstLarge; i < scene.size(); i++ ) {
            tree->addPrimitive(0, i);
        }
    }

    ~ClusteredScene()
    {
        delete tree;
    }

    const Scene &getScene() const
    {
        return scene;
    }

    const SpatialGroupTree &getTree() const
    {
        return *tree;
    }
};

/**
C++ port note: the worker lambda of the concurrent cases of the cpp port.
One shared index, one workspace and one test per worker; with `alternate`
the even rays are closest hit queries to 1e30 and the odd ones any hit
queries to 1.
*/
class SpatialIndexTestWorker : public Runnable {
  private:
    const SpatialIndex *index;
    const Scene *scene;
    const ArrayList<Vector3Dd> *origins;
    const ArrayList<Vector3Dd> *directions;
    ArrayList<Answer> *answers;
    int worker;
    int numberOfWorkers;
    BOOLEAN alternate;

  public:
    SpatialIndexTestWorker() :
        index(NULL), scene(NULL), origins(NULL), directions(NULL), answers(NULL),
        worker(0), numberOfWorkers(1), alternate(FALSE)
    {
    }

    virtual void run()
    {
        SpatialIndexWorkspace workspace(index->getWorkspaceSize());
        for ( long int i = worker; i < origins->size(); i += numberOfWorkers ) {
            if ( alternate ) {
                const SpatialQueryMode::Value mode = i % 2 == 0 ? SpatialQueryMode::CLOSEST_HIT : SpatialQueryMode::ANY_HIT;
                (*answers).get(i) = ask(*index, *scene, (*origins).get(i), (*directions).get(i), 0.0, i % 2 == 0 ? 1e30 : 1.0, mode, workspace);
            } else {
                (*answers).get(i) = ask(*index, *scene, (*origins).get(i), (*directions).get(i), 0.0, 1e30, SpatialQueryMode::CLOSEST_HIT, workspace);
            }
        }
    }

    void setIndex(const SpatialIndex *value) { index = value; }
    void setScene(const Scene *value) { scene = value; }
    void setOrigins(const ArrayList<Vector3Dd> *value) { origins = value; }
    void setDirections(const ArrayList<Vector3Dd> *value) { directions = value; }
    void setAnswers(ArrayList<Answer> *value) { answers = value; }
    void setWorker(int value) { worker = value; }
    void setNumberOfWorkers(int value) { numberOfWorkers = value; }
    void setAlternate(BOOLEAN value) { alternate = value; }
};

/** Runs the workers (C++ port note: one after the other without pthreads) */
inline void
runWorkers(SpatialIndexTestWorker *workers, const int numberOfWorkers)
{
    int w;
#ifndef VITRAL_WITHOUT_PTHREADS
    Thread *threads[4];
    for ( w = 0; w < numberOfWorkers; w++ ) {
        threads[w] = new Thread(&workers[w]);
        threads[w]->start();
    }
    for ( w = 0; w < numberOfWorkers; w++ ) {
        threads[w]->join();
        delete threads[w];
    }
#else
    // C++ port note: a single threaded build starts no thread (see
    // PosixThreads.h); the workers run one after the other
    for ( w = 0; w < numberOfWorkers; w++ ) {
        workers[w].run();
    }
#endif
}

#endif
