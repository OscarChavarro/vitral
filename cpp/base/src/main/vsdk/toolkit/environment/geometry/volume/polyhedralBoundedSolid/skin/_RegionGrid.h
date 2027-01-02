#ifndef ___REGION_GRID__
#define ___REGION_GRID__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

/**
The lines that divide a region. When it has only right angles they go in two
directions, and cross the whole region; if not, there are only points in its
border.
*/
class _RegionGrid final {
  private:
    double tolerance;
    // In the directions of the lines, when there are only right angles
    java::ArrayList<java::ArrayList<Vector2Dd>> contours;
    // The first direction of the lines, if `isStraight`: there are only right angles
    Vector2Dd axis;
    bool isStraight;
    // Sorted: the lines of constant first coordinate, and the ones of the second
    java::ArrayList<double> lines[2];
    double bounds[4];

    java::ArrayList<java::ArrayList<Vector2Dd>> triangulate(double largestSize) const;
    static bool findAxis(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
        Vector2Dd &axis);
    void addLine(int direction, double value, java::ArrayList<Vector2Dd> &ends);
    static java::ArrayList<double> divideIntervals(const java::ArrayList<double> &values, double limit);
    static double smallestInterval(const java::ArrayList<double> &values);
    Vector2Dd turned(const Vector2Dd &point) const;
    Vector2Dd returned(double first, double second) const;

  public:
    // Only used by the elements of a list
    _RegionGrid();
    /**
    @param ends receives the points where its lines meet its border
    */
    _RegionGrid(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
        java::ArrayList<Vector2Dd> &ends);

    /**
    Makes a corner in a point, when it is in the border of the region.

    @param ends receives the points where the new lines meet the border
    */
    void addBorderPoint(const Vector2Dd &point, java::ArrayList<Vector2Dd> &ends);
    /**
    @param largestSize 0 for any
    @param largestProportion 0 for any
    @param smallestSize length of the parts that the proportion can ask for
    @return rectangles or triangles, counterclockwise
    */
    java::ArrayList<java::ArrayList<Vector2Dd>> divide(double largestSize, double largestProportion,
        double smallestSize) const;
};

#endif
