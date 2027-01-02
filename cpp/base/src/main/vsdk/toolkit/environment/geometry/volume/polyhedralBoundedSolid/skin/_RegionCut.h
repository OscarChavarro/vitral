#ifndef ___REGION_CUT__
#define ___REGION_CUT__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

/**
A segment inside of a region, from a corner where it is concave to another
place of its border.
*/
class _RegionCut final {
  private:
    long startContour;
    long startIndex;
    Vector2Dd end;
    double length;
    // Place of the end: a corner, or the side that begins in it
    long endContour;
    long endIndex;
    bool isEndCorner;
    bool isSolvingBoth;

    _RegionCut(long startContour, long startIndex, const Vector2Dd &end, double length, long endContour,
        long endIndex, bool isEndCorner, bool isSolvingBoth);

    bool isBetterThan(const _RegionCut &other, double tolerance) const;
    static bool isConcave(const java::ArrayList<Vector2Dd> &contour, long index, double tolerance);
    static double turn(const Vector2Dd &from, const Vector2Dd &to);
    static bool isGoingInside(const java::ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction);
    static bool shoot(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, long startContour, long startIndex,
        const Vector2Dd &direction, double tolerance, _RegionCut &nearest);
    static bool isSolving(const java::ArrayList<Vector2Dd> &contour, long index, const Vector2Dd &direction,
        double tolerance);
    static java::ArrayList<Vector2Dd> rotated(const java::ArrayList<Vector2Dd> &contour, long first);

  public:
    // To be filled by `findBest`
    _RegionCut();

    /**
    @param best receives the cut
    @return false when the region is concave nowhere
    */
    static bool findBest(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
        _RegionCut &best);
    /**
    Cuts the region.

    @param parts receives the two parts, or only one when the cut joins two
    contours
    */
    void apply(const java::ArrayList<java::ArrayList<Vector2Dd>> &region, double tolerance,
        java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> &parts) const;
};

#endif
