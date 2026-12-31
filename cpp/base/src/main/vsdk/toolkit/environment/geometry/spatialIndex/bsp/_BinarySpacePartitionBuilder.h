#ifndef ___BINARY_SPACE_PARTITION_BUILDER__
#define ___BINARY_SPACE_PARTITION_BUILDER__

#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionTree.h"

/**
Makes a `BinarySpacePartitionTree` for some boxes, with planes across the axes.
It divides a part of space where the surface area heuristic says that a ray needs
the fewest tests, among `PLANES` places in each axis, and stops when no plane is
better than testing all the boxes ([WALD2007], with planes instead of groups).
*/
class _BinarySpacePartitionBuilder final {
  public:
    /** The places where a plane is tried, in each axis */
    static constexpr int PLANES = 33;

  private:
    // A part of space that is or will be an element of the tree
    class Part {
      private:
        AxisAlignedBoundingBox space;
        java::ArrayList<int> boxes;
        // The plane that divides it, if the axis is not negative
        int axis;
        double place;

      public:
        Part(): axis(-1), place(0) {}
        explicit Part(const AxisAlignedBoundingBox &space): space(space), axis(-1), place(0) {}

        const AxisAlignedBoundingBox &getSpace() const { return space; }
        const java::ArrayList<int> &getBoxes() const { return boxes; }
        void add(int box) { boxes.add(box); }
        bool isDivided() const { return axis >= 0; }
        int getAxis() const { return axis; }
        double getPlace() const { return place; }
        void divide(int inAxis, double inPlace) { axis = inAxis; place = inPlace; }
    };

    /// BORROW: boxes of the caller; must outlive this object; never deleted here.
    const java::ArrayList<double> &boxes;
    /// BORROW: tree of the caller, which this object fills; must outlive it; never deleted here.
    BinarySpacePartitionTree &tree;
    int maximumLeafSize;

    double getMinimum(int box, int axis) const { return boxes.get(6*box + axis); }
    double getMaximum(int box, int axis) const { return boxes.get(6*box + 3 + axis); }
    void choosePlane(Part &part) const;
    void tryAxis(const Part &part, int axis, double *leastCostRef, int *bestAxisRef, double *bestPlaceRef) const;

  public:
    _BinarySpacePartitionBuilder(const java::ArrayList<double> &boxes, int maximumLeafSize,
        BinarySpacePartitionTree &tree);

    /**
    Adds everything to the tree, which has to be empty, and finishes it
    @param space the box around all the boxes; the empty ones are left out
    */
    void build(const AxisAlignedBoundingBox &space);
};

#endif
