#ifndef ___PLANAR_CONTOURS__
#define ___PLANAR_CONTOURS__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

class Polygon2D;

/**
Operations over sets of closed contours of a plane. The inside is at the left
of each contour: the outer ones are counterclockwise, and the holes clockwise.
*/
class _PlanarContours final {
  private:
    static bool isInsideContour(const java::ArrayList<Vector2Dd> &contour, const Vector2Dd &point);
    static long findOwner(const java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> &parts,
        const java::ArrayList<Vector2Dd> &hole, double tolerance);
    static Vector2Dd pointAtLeft(const java::ArrayList<Vector2Dd> &contour, double tolerance);
    static void addContours(const Polygon2D &polygon, double tolerance,
        java::ArrayList<java::ArrayList<Vector2Dd>> &result);
    static double contactFractionOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &first,
        const java::ArrayList<java::ArrayList<Vector2Dd>> &second, double tolerance);

  public:
    _PlanarContours() = delete;

    static double cross(const Vector2Dd &first, const Vector2Dd &second);
    static double dot(const Vector2Dd &first, const Vector2Dd &second);
    static Vector2Dd direction(const Vector2Dd &from, const Vector2Dd &to);
    static const Vector2Dd &next(const java::ArrayList<Vector2Dd> &contour, long index);
    static const Vector2Dd &previous(const java::ArrayList<Vector2Dd> &contour, long index);

    /**
    @return the area, negative for a hole
    */
    static double signedArea(const java::ArrayList<Vector2Dd> &contour);
    static double areaOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours);
    static double distanceToSegment(const Vector2Dd &point, const Vector2Dd &start, const Vector2Dd &end);
    /**
    @return whether the point is inside of an odd number of contours. In a
    border the answer can be any
    */
    static bool contains(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, const Vector2Dd &point);
    static bool isInBorder(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, const Vector2Dd &point,
        double tolerance);

    /**
    @param boundsRef receives the smallest coordinates of the contours and then
    the largest ones: 4 numbers
    */
    /// BORROW: `boundsRef`: valid during the call; never deleted here.
    static void boundsOf(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, double *boundsRef);
    /// BORROW: `firstRef`, `secondRef`: valid during the call; never deleted here.
    static bool areApart(const double *firstRef, const double *secondRef, double tolerance);

    /**
    Divides the contours of `subject` by the ones of `clip`.

    @param inner receives the points that are in both
    @param outer receives the points that are only in the subject
    @throws ArithmeticException if it cannot be done, as the next ones
    */
    static void divide(const java::ArrayList<java::ArrayList<Vector2Dd>> &clip,
        const java::ArrayList<java::ArrayList<Vector2Dd>> &subject, double tolerance,
        java::ArrayList<java::ArrayList<Vector2Dd>> &inner, java::ArrayList<java::ArrayList<Vector2Dd>> &outer);
    static java::ArrayList<java::ArrayList<Vector2Dd>> unite(const java::ArrayList<java::ArrayList<Vector2Dd>> &first,
        const java::ArrayList<java::ArrayList<Vector2Dd>> &second, double tolerance);
    /**
    @return each connected part, with its outline first and then its holes
    */
    static java::ArrayList<java::ArrayList<java::ArrayList<Vector2Dd>>> separate(
        const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, double tolerance);
    /**
    @return the contour without the corners where it goes straight
    */
    static java::ArrayList<Vector2Dd> straightened(const java::ArrayList<Vector2Dd> &contour, double tolerance);
    /**
    @param polygon receives the contours; it has to be empty
    */
    static void toPolygon(const java::ArrayList<java::ArrayList<Vector2Dd>> &contours, Polygon2D &polygon);
};

#endif
