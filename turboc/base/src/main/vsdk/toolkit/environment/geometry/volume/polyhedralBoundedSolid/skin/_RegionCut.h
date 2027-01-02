#ifndef ___REGION_CUT__
#define ___REGION_CUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

/**
A segment inside of a region, from a corner where it is concave to another
place of its border.
*/
class _RegionCut {
  private:
    long startContour;
    long startIndex;
    Vector2Dd end;
    double length;
    // Place of the end: a corner, or the side that begins in it
    long endContour;
    long endIndex;
    BOOLEAN isEndCorner;
    BOOLEAN isSolvingBoth;

    _RegionCut(long startContour, long startIndex, const Vector2Dd &end, double length, long endContour,
        long endIndex, BOOLEAN isEndCorner, BOOLEAN isSolvingBoth);

    BOOLEAN isBetterThan(const _RegionCut &other, double tolerance) const;
    static BOOLEAN isConcave(const ArrayList<Vector2Dd> &contour, long index, double tolerance);
    static double turn(const Vector2Dd &from, const Vector2Dd &to);
    static BOOLEAN isGoingInside(const ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction);
    static BOOLEAN shoot(const ArrayList<ArrayList<Vector2Dd> > &region, long startContour, long startIndex,
        const Vector2Dd &direction, double tolerance, _RegionCut &nearest);
    static BOOLEAN isSolving(const ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction,
        double tolerance);
    static ArrayList<Vector2Dd> rotated(const ArrayList<Vector2Dd> &contour, long first);

  public:
    // To be filled by `findBest`
    _RegionCut();

    /**
    @param best receives the cut
    @return falsefalse when the region is concave nowhere
    */
    static BOOLEAN findBest(const ArrayList<ArrayList<Vector2Dd> > &region, double tolerance,
        _RegionCut &best);
    /**
    Cuts the region.

    @param parts receives the two parts, or only one when the cut joins two
    contours
    */
    void apply(const ArrayList<ArrayList<Vector2Dd> > &region, double tolerance,
        ArrayList<ArrayList<ArrayList<Vector2Dd> > > &parts) const;
};

#endif
