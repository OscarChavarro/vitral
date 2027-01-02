#ifndef __BSP_SUBDIVISION__
#define __BSP_SUBDIVISION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionCell.h"

/**
The space that some polygons divide, until none of them crosses a cell: the
tree, and which polygons are on the walls of each one of its leaves. The
polygons are of the program, which names them by their place in its list.
It does not change after it is made.
*/
class BinarySpacePartitionSubdivision {
  private:
    /// OWN: deleted in `BinarySpacePartitionSubdivision::~BinarySpacePartitionSubdivision`.
    BinarySpacePartitionTree *tree;
    double tolerance;
    ArrayList<int> polygonPlanes;
    ArrayList<ArrayList<int> > leafPolygons;

    // Not copyable
    BinarySpacePartitionSubdivision(const BinarySpacePartitionSubdivision &other);
    BinarySpacePartitionSubdivision &operator=(const BinarySpacePartitionSubdivision &other);

  public:
    /**
    @param tree already finished
    @param polygonPlanes for each polygon, the index of its plane in the tree
    @param leafPolygons for each leaf, its polygons, from the lowest index
    */
    /// OWN: `tree`: ownership passes to this object; deleted in the destructor.
    BinarySpacePartitionSubdivision(BinarySpacePartitionTree *tree, double tolerance,
        const ArrayList<int> &polygonPlanes, const ArrayList<ArrayList<int> > &leafPolygons):
        tree(tree), tolerance(tolerance), polygonPlanes(polygonPlanes), leafPolygons(leafPolygons) {}
    ~BinarySpacePartitionSubdivision() { delete tree; }

    const BinarySpacePartitionTree &getTree() const { return *tree; }
    /** The one of the cells: what is nearer than it to a plane is on the plane */
    double getTolerance() const { return tolerance; }
    int getPolygonCount() const { return (int)polygonPlanes.size(); }
    /** The plane of a polygon, by its index in the tree. Its front can be at any side of the polygon */
    int getPlaneIndexOf(int polygon) const { return polygonPlanes.get(polygon); }
    /** The polygons that have a part in the walls of a leaf */
    const ArrayList<int> &getPolygonsOf(int leaf) const { return leafPolygons.get(leaf); }
    BinarySpacePartitionCell makeCell(int leaf) const;
    /** The nodes from the root to the leaf that is the farthest from it */
    int getDepth() const;
};

#endif
