//= References:                                                             =
//= [KALR1989] Kalra, Devendra and Barr, Alan H. "Guaranteed Ray            =
//=     Intersections with Implicit Surfaces", Computer Graphics 23(3),     =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[KALR1989]_*.pdf                                =
//= [MITC1990] Mitchell, Don P. "Robust Ray Intersection with Interval      =
//=     Arithmetic", Proceedings of Graphics Interface '90, 1990.           =
//=     PDF: doc/references/[MITC1990]_*.pdf                                =

#ifndef __SURFACE_OCTREE__
#define __SURFACE_OCTREE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class IntervalField;
class LipschitzField;

/**
The boxes where the surface of a field may be: "Algorithm A, Space Pruning" of
[KALR1989], section 3.1, organized in an octree as in its section 4.4. A box is
thrown away when the bound L of the field proves that it has no surface, or
when the values of the field in it, evaluated with intervals, do not have a
zero: the change that [MITC1990], section 5, suggests.

The other boxes are those with vertices at both sides of the surface, and those
of the last level that nothing decided.

Departure from the paper: a box is tested before its initial subdivision too,
so large empty boxes are not divided.
*/
class SurfaceOctree {
  private:
    struct Node {
        Vector3Dd minimum; // Around its children
        Vector3Dd maximum;
        int children[8]; // Indices in `nodes`
        int numberOfChildren; // 0 in a leaf
        Node() : numberOfChildren(0) {}
    };

    /** Levels after the initial ones, for the boxes that nothing decides */
    static const int EXTRA_LEVELS = 3;

    java::ArrayList<Node> nodes; // The last one is the root
    int numberOfLeaves;

    static bool isEmpty(const LipschitzField& field, const IntervalField* intervalsRef, const Vector3Dd& minimum,
        const Vector3Dd& maximum);
    int subdivide(const LipschitzField& field, const IntervalField* intervalsRef, const Vector3Dd& minimum, const Vector3Dd& maximum, int level,
        int initialLevels);
    static bool straddles(const LipschitzField& field, const Vector3Dd& minimum, const Vector3Dd& maximum);

  public:
    static const int MAXIMUM_INITIAL_LEVELS = 7;

    /** Boxes that a ray crosses, in order: call `next` until it gives false */
    class Traversal {
      private:
        struct Pending {
            int node;
            double nearT;
            double farT;
        };
        static const int CAPACITY = 8 * (MAXIMUM_INITIAL_LEVELS + EXTRA_LEVELS + 1);

        /// BORROW: octree that is traversed; valid during the call that makes this object; never
        /// deleted here.
        const SurfaceOctree& octree;
        Vector3Dd origin;
        Vector3Dd direction;
        double firstT;
        double lastT;
        Pending pending[CAPACITY];
        int count;

        void add(int node);

      public:
        Traversal(const SurfaceOctree& octree, const Vector3Dd& origin, const Vector3Dd& direction, double firstT,
            double lastT);
        bool next(double& outNearT, double& outFarT);
    };

    /**
    @param minimum, maximum box that contains the surface
    @param initialLevels subdivisions of the box before accepting parts of it
    @param intervalsRef the same field, to discard boxes with intervals, or null
    to do it with its Lipschitz constants
    */
    /// BORROW: `intervalsRef`: valid during the call; never deleted here.
    SurfaceOctree(const LipschitzField& field, const Vector3Dd& minimum, const Vector3Dd& maximum,
        int initialLevels, const IntervalField* intervalsRef = nullptr);

    int getNumberOfLeaves() const { return numberOfLeaves; }
};

#endif
