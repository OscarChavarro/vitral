#ifndef __CURVE_SAMPLER__
#define __CURVE_SAMPLER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class DifferentiableCurve;

/**
Approximates a stretch of a curve with a polyline: between two of its points
the tangent turns less than an angle, and the curve is closer than a distance
to the segment.
*/
class CurveSampler {
public:
    /**
    @param curve curve to approximate. BORROW: it has to live as long as this
    object; never deleted here
    @param angularDeflection largest angle, in radians, that the tangent turns
    between two points
    @param linearDeflection largest distance to the segments, in the units of
    the curve
    */
    CurveSampler(const DifferentiableCurve& curve, double angularDeflection, double linearDeflection);

    /**
    Replaces the points by the ones of a stretch.
    @param breaks increasing parameters where the curve may have a corner:
    there is a point in each one inside of the stretch
    */
    void divide(double first, double last, const ArrayList<double>& breaks);

    /// Parameters of the points, increasing, with the ends of the stretch
    const ArrayList<double>& getParameters() const { return parameters; }
    const ArrayList<Vector3Dd>& getPoints() const { return points; }

private:
    /// BORROW: see the constructor.
    const DifferentiableCurve& curve;
    double angularDeflection;
    double linearDeflection;
    ArrayList<double> parameters;
    ArrayList<Vector3Dd> points;

    void addStretch(double first, double last, int bisections);
    BOOLEAN isNearlyStraight(double first, double last) const;
};

#endif
