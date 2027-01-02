//= References:                                                             =
//= [FUCH1980] Fuchs, Henry; Kedem, Zvi M.; Naylor, Bruce F. "On Visible   =
//=     Surface Generation by a Priori Tree Structures", Computer Graphics  =
//=     14(3) (SIGGRAPH '80), 124-133, 1980. DOI: 10.1145/800250.807481.    =
//= [FUNK1998] Funkhouser, Thomas; Carlbom, Ingrid; Elko, Gary; Pingali,    =
//=     Gopal; Sondhi, Mohan; West, Jim. "A Beam Tracing Approach to        =
//=     Acoustic Modeling for Interactive Virtual Environments", SIGGRAPH   =
//=     98, 21-32, 1998. DOI: 10.1145/280814.280818.                        =

#ifndef __BINARY_SPACE_PARTITION_POLYGON_BUILDER__
#define __BINARY_SPACE_PARTITION_POLYGON_BUILDER__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.h"

/**
Divides a box with the planes of some convex polygons, until no polygon crosses
the inside of a cell ([FUCH1980]). The cells are all the space of the box: the
air, what is inside of the walls and what is out of them, as the spatial
subdivision of [FUNK1998].

Each part is divided by the plane of one of the polygons that cross it, the one
with the lowest cost: how many polygons it cuts, each one `splitWeight` times,
and how different are the counts of its two sides, less the polygons that are on
it, which are done. With the same cost, the plane of the first polygon wins, so
the same list gives always the same tree.

The tolerance is the one of `BinarySpacePartitionCell`. Polygons nearer than it
to one plane have the same one, and it is the plane of the largest of them,
because the one of a small polygon is less exact.
*/
class BinarySpacePartitionPolygonBuilder final {
  public:
    /** The cost of a cut that makes few cells in buildings */
    static constexpr double DEFAULT_SPLIT_WEIGHT = 16;

  private:
    // A polygon, or the part of it that is in a part of space
    class Fragment {
      private:
        int polygon;
        java::ArrayList<Vector3Dd> corners;

      public:
        // Only used by the elements of a list
        Fragment(): polygon(0) {}
        Fragment(int polygon, const java::ArrayList<Vector3Dd> &corners): polygon(polygon), corners(corners) {}

        int getPolygon() const { return polygon; }
        const java::ArrayList<Vector3Dd> &getCorners() const { return corners; }
    };

    // A part of space that is or will be an element of the tree
    class Part {
      private:
        BinarySpacePartitionCell cell;
        int parentNode;
        int side;
        // The ones that cross it
        java::ArrayList<Fragment> inner;
        // The ones on its walls
        java::ArrayList<Fragment> border;

      public:
        /** @param parentNode -1 for the whole box */
        Part(const BinarySpacePartitionCell &cell, int parentNode, int side):
            cell(cell), parentNode(parentNode), side(side) {}

        const BinarySpacePartitionCell &getCell() const { return cell; }
        int getParentNode() const { return parentNode; }
        int getSide() const { return side; }
        const java::ArrayList<Fragment> &getInner() const { return inner; }
        java::ArrayList<Fragment> &getInner() { return inner; }
        const java::ArrayList<Fragment> &getBorder() const { return border; }
        java::ArrayList<Fragment> &getBorder() { return border; }
    };

    AxisAlignedBoundingBox domain;
    double tolerance;
    double splitWeight;
    /// It has the planes from the start, and the rest at the end
    /// OWN: handed to the subdivision, or deleted in the destructor.
    BinarySpacePartitionTree *tree;
    java::ArrayList<int> polygonPlanes;
    // For each node, in the order of their index: its plane, its two children, and its box
    java::ArrayList<int> nodePlanes;
    java::ArrayList<BinarySpacePartitionElement> nodeChildren;
    java::ArrayList<AxisAlignedBoundingBox> nodeBounds;
    java::ArrayList<AxisAlignedBoundingBox> leafBounds;
    java::ArrayList<java::ArrayList<int>> leafPolygons;

    BinarySpacePartitionPolygonBuilder(const AxisAlignedBoundingBox &domain, double tolerance, double splitWeight);
    ~BinarySpacePartitionPolygonBuilder();

    /// OWN (return): new object; the caller deletes it.
    BinarySpacePartitionSubdivision *build(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons);
    void finishTree();

    static Vector3Dd doubleAreaOf(const java::ArrayList<Vector3Dd> &polygon);
    static InfinitePlane planeOf(const java::ArrayList<Vector3Dd> &polygon, const Vector3Dd &doubleArea);
    void findPlanes(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons);
    int findPlane(int polygon, const java::ArrayList<Vector3Dd> &corners, const Vector3Dd &doubleArea);
    int sideOf(const java::ArrayList<Vector3Dd> &corners, const InfinitePlane &plane) const;

    /// OWN: `pending`: receives new parts, which the caller deletes.
    void divide(const Part &part, java::ArrayList<Part *> &pending);
    int takeBest(const Part &part, java::ArrayList<int> &candidates) const;
    double costOf(const Part &part, int plane) const;
    bool crosses(const BinarySpacePartitionCell &cell, const InfinitePlane &plane) const;
    /// OWN: `pending`: receives new parts, which the caller deletes.
    void split(const Part &part, int plane, const BinarySpacePartitionCell &front,
        const BinarySpacePartitionCell &back, java::ArrayList<Part *> &pending);
    void clip(const Fragment &fragment, const InfinitePlane &plane, int side,
        java::ArrayList<Fragment> &result) const;
    void addLeaf(const Part &part);
    static void addPolygons(const java::ArrayList<Fragment> &fragments, java::ArrayList<int> &found);
    void setChild(const Part &part, const BinarySpacePartitionElement &child);

  public:
    BinarySpacePartitionPolygonBuilder(const BinarySpacePartitionPolygonBuilder &other) = delete;
    BinarySpacePartitionPolygonBuilder &operator=(const BinarySpacePartitionPolygonBuilder &other) = delete;

    /**
    @param polygons convex and plane, inside of the domain; they can cross each
    other, and be one over the other
    @param domain the space that is divided, with its border out of all of them
    when what is around them has to be a cell
    @param tolerance a positive length
    @param splitWeight the cost of cutting a polygon; `DEFAULT_SPLIT_WEIGHT`
    @throws IllegalArgumentException if the tolerance is not positive, if the
    domain is thinner than it, or with the index of a polygon that has no area,
    is not plane, or goes out of the domain
    */
    /// OWN (return): new object; the caller deletes it.
    static BinarySpacePartitionSubdivision *build(const java::ArrayList<java::ArrayList<Vector3Dd>> &polygons,
        const AxisAlignedBoundingBox &domain, double tolerance, double splitWeight);
};

#endif
