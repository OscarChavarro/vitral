#ifndef ___PLANAR_CONTOURS__
#define ___PLANAR_CONTOURS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

class Polygon2D;

/**
Operations over sets of closed contours of a plane. The inside is at the left
of each contour: the outer ones are counterclockwise, and the holes clockwise.
*/
class _PlanarContours {
  private:
    static BOOLEAN isInsideContour(const ArrayList<Vector2Dd> &contour, const Vector2Dd &point);
    static long findOwner(const ArrayList<ArrayList<ArrayList<Vector2Dd> > > &parts,
        const ArrayList<Vector2Dd> &hole, double tolerance);
    static Vector2Dd pointAtLeft(const ArrayList<Vector2Dd> &contour, double tolerance);
    static void addContours(const Polygon2D &polygon, double tolerance,
        ArrayList<ArrayList<Vector2Dd> > &result);
    static double contactFractionOf(const ArrayList<ArrayList<Vector2Dd> > &first,
        const ArrayList<ArrayList<Vector2Dd> > &second, double tolerance);

  public:
    static double cross(const Vector2Dd &first, const Vector2Dd &second);
    static double dot(const Vector2Dd &first, const Vector2Dd &second);
    static Vector2Dd direction(const Vector2Dd &from, const Vector2Dd &to);
    static const Vector2Dd &next(const ArrayList<Vector2Dd> &contour, long index);
    static const Vector2Dd &previous(const ArrayList<Vector2Dd> &contour, long index);

    /**
    @return the area, negative for a hole
    */
    static double signedArea(const ArrayList<Vector2Dd> &contour);
    static double areaOf(const ArrayList<ArrayList<Vector2Dd> > &contours);
    static double distanceToSegment(const Vector2Dd &point, const Vector2Dd &start, const Vector2Dd &end);
    /**
    @return whether the point is inside of an odd number of contours. In a
    border the answer can be any
    */
    static BOOLEAN contains(const ArrayList<ArrayList<Vector2Dd> > &contours, const Vector2Dd &point);
    static BOOLEAN isInBorder(const ArrayList<ArrayList<Vector2Dd> > &contours, const Vector2Dd &point,
        double tolerance);

    /**
    @param boundsRef receives the smallest coordinates of the contours and then
    the largest ones: 4 numbers
    */
    /// BORROW: `boundsRef`: valid during the call; never deleted here.
    static void boundsOf(const ArrayList<ArrayList<Vector2Dd> > &contours, double *boundsRef);
    /// BORROW: `firstRef`, `secondRef`: valid during the call; never deleted here.
    static BOOLEAN areApart(const double *firstRef, const double *secondRef, double tolerance);

    /**
    Divides the contours of `subject` by the ones of `clip`.

    @param inner receives the points that are in both
    @param outer receives the points that are only in the subject
    @throws ArithmeticException if it cannot be done, as the next ones
    */
    static void divide(const ArrayList<ArrayList<Vector2Dd> > &clip,
        const ArrayList<ArrayList<Vector2Dd> > &subject, double tolerance,
        ArrayList<ArrayList<Vector2Dd> > &inner, ArrayList<ArrayList<Vector2Dd> > &outer);
    static ArrayList<ArrayList<Vector2Dd> > unite(const ArrayList<ArrayList<Vector2Dd> > &first,
        const ArrayList<ArrayList<Vector2Dd> > &second, double tolerance);
    /**
    @return each connected part, with its outline first and then its holes
    */
    static ArrayList<ArrayList<ArrayList<Vector2Dd> > > separate(
        const ArrayList<ArrayList<Vector2Dd> > &contours, double tolerance);
    /**
    @return the contour without the corners where it goes straight
    */
    static ArrayList<Vector2Dd> straightened(const ArrayList<Vector2Dd> &contour, double tolerance);
    /**
    @param polygon receives the contours; it has to be empty
    */
    static void toPolygon(const ArrayList<ArrayList<Vector2Dd> > &contours, Polygon2D &polygon);
};

#endif
