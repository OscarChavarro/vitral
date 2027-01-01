#ifndef __SURFACE_GRID_SAMPLER__
#define __SURFACE_GRID_SAMPLER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class DifferentiableSurface;

/**
Chooses the lines of constant u and v of a grid that approximates a rectangle
of the parametric plane of a surface, and gives the normals at its points. It
only evaluates the surface: it knows nothing about borders or solids.

The lines are close enough for the normal to turn less than an angle, and the
surface to be closer than a distance to the chords, between two of them. This
is checked on some lines of the other direction, not in the whole cell:
`refineCells` checks the cells.
*/
class SurfaceGridSampler {
public:
    /**
    @param surface surface to approximate. BORROW: it has to live as long as
    this object; never deleted here
    @param angularDeflection largest angle, in radians, that the normal turns
    between two lines
    @param linearDeflection largest distance to the chords, in the units of
    the surface
    */
    SurfaceGridSampler(const DifferentiableSurface& surface, double angularDeflection, double linearDeflection);

    virtual ~SurfaceGridSampler() {}

    /**
    Sets the rectangle to approximate, without lines in its interior.
    */
    void setRange(double uFirst, double uLast, double vFirst, double vLast);

    /**
    Chooses the lines of the current range.
    @param uBreaks increasing parameters where the surface may have a corner
    in the direction of u: there is a line in each one inside of the range
    @param vBreaks the same for v
    */
    void divide(const java::ArrayList<double>& uBreaks, const java::ArrayList<double>& vBreaks);

    /**
    Adds lines where the center of a cell, or the one of any of the triangles
    made with its diagonal from (u, v) to the next u and v, is farther than
    the linear deflection from the surface.
    */
    void refineCells();

    /// Parameters of the lines, with the ends of the range
    const java::ArrayList<double>& getULines() const { return uLines; }
    const java::ArrayList<double>& getVLines() const { return vLines; }

    /// Factors that make squares of side 1 of the cells; without interior lines, the average lengths of the surface
    double getUScale() const { return uScale; }
    double getVScale() const { return vScale; }

    /**
    @return the unit normal of the surface, or the one of a point very close
    to it, towards the center of the range, where the surface has none (the
    pole of a sphere, the apex of a cone)
    */
    Vector3Dd evaluateNormal(double u, double v) const;

protected:
    /**
    The only two evaluations of the surface. A derived class can replace them
    when it has the same surface moved to another place, or a faster way.
    */
    virtual Vector3Dd evaluatePoint(double u, double v) const;
    virtual void computeFirstDerivatives(double u, double v, Vector3Dd& derivativeU, Vector3Dd& derivativeV) const;

private:
    /// BORROW: see the constructor.
    const DifferentiableSurface& surface;
    double angularDeflection;
    double linearDeflection;
    double uFirst;
    double uLast;
    double vFirst;
    double vLast;
    double uLength;
    double vLength;
    double uScale;
    double vScale;
    java::ArrayList<double> uLines;
    java::ArrayList<double> vLines;

    bool computeNormal(double u, double v, Vector3Dd& normal) const;
    bool isNearlyFlat(bool alongU, double first, double last, double other) const;
    bool areNearlyFlat(bool alongU, double first, double last, int parts, double otherFirst, double otherLast) const;
    bool isCellClose(double uStart, double uEnd, double vStart, double vEnd, bool& outAlongU) const;
    static double deflectionOfChord(const Vector3Dd& start, const Vector3Dd& end, const Vector3Dd& point);
    static java::ArrayList<double> halve(
        const java::ArrayList<double>& parameters, const java::ArrayList<bool>& marks);
    java::ArrayList<double> divideDirection(bool alongU, double first, double last, double otherFirst, double otherLast,
        const java::ArrayList<double>& breaks) const;
    double averageLength(bool alongU, double first, double last, double otherFirst, double otherLast) const;
    static java::ArrayList<double> refineEvenly(const java::ArrayList<double>& parameters, int parts);
};

#endif
