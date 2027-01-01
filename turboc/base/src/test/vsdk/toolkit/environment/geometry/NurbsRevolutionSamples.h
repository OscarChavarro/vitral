#ifndef __NURBS_REVOLUTION_SAMPLES__
#define __NURBS_REVOLUTION_SAMPLES__

#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/** Exact NURBS surfaces of revolution around the z axis: u turns around it, and v goes along the profile. */
class NurbsRevolutionSamples {
public:
    /**
    With the knots of a profile of arcs of degree 2, or of segments if the
    degree is 1.
    @param profile poles of the profile: distance to the axis, height and
    weight of each one
    */
    /// BORROW: `profile`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static NurbsSurface* revolve(const double (*profile)[3], int count, int degree)
    {
        const double xs[9] = {1, 1, 0, -1, -1, -1, 0, 1, 1};
        const double ys[9] = {0, 1, 1, 1, 0, -1, -1, -1, 0};
        RangedArray2D<Vector3Dd> poles(1, 9, 1, count);
        RangedArray2D<double> weights(1, 9, 1, count);
        for ( int i = 0; i < 9; i++ ) {
            for ( int j = 0; j < count; j++ ) {
                const double radius = profile[j][0];
                poles.setValue(i + 1, j + 1, Vector3Dd(radius * xs[i], radius * ys[i], profile[j][1]));
                weights.setValue(i + 1, j + 1, profile[j][2] * (i % 2 == 1 ? sqrt(0.5) : 1.0));
            }
        }
        const int spans = (count - 1) / degree;
        return new NurbsSurface(poles, weights, getKnots(4), getKnots(spans), getMultiplicities(4, 2),
            getMultiplicities(spans, degree), 2, degree);
    }

    /// OWN (return): new object; the caller deletes it.
    static NurbsSurface* createSphere(double radius)
    {
        const double w = sqrt(0.5);
        const double profile[5][3] = {
            {0, -radius, 1}, {radius, -radius, w}, {radius, 0, 1}, {radius, radius, w}, {0, radius, 1}};
        return revolve(profile, 5, 2);
    }

    /// OWN (return): new object; the caller deletes it.
    static NurbsSurface* createTorus(double major, double minor)
    {
        const double w = sqrt(0.5);
        const double profile[9][3] = {
            {major + minor, 0, 1}, {major + minor, minor, w}, {major, minor, 1}, {major - minor, minor, w},
            {major - minor, 0, 1}, {major - minor, -minor, w}, {major, -minor, 1}, {major + minor, -minor, w},
            {major + minor, 0, 1}};
        return revolve(profile, 9, 2);
    }

    /// OWN (return): new object; the caller deletes it.
    static NurbsSurface* createOpenCylinder(double radius, double height)
    {
        const double profile[2][3] = {{radius, 0, 1}, {radius, height, 1}};
        return revolve(profile, 2, 1);
    }

    /** Waves in both directions, over the square from (0, 0) to (1, 1). */
    /// OWN (return): new object; the caller deletes it.
    static NurbsSurface* createWaves()
    {
        RangedArray2D<Vector3Dd> poles(1, 7, 1, 7);
        int i;
        for ( i = 0; i < 7; i++ ) {
            for ( int j = 0; j < 7; j++ ) {
                poles.setValue(i + 1, j + 1, Vector3Dd(i / 6.0, j / 6.0, 0.2 * sin(1.9 * i) * cos(1.3 * j)));
            }
        }
        RangedArray<double> knots(1, 5);
        RangedArray<int> multiplicities(1, 5);
        for ( i = 1; i <= 5; i++ ) {
            knots.setValue(i, i - 1);
            multiplicities.setValue(i, i == 1 || i == 5 ? 4 : 1);
        }
        return new NurbsSurface(poles, knots, knots, multiplicities, multiplicities, 3, 3);
    }

private:
    static RangedArray<double> getKnots(int spans)
    {
        RangedArray<double> knots(1, spans + 1);
        for ( int i = 0; i <= spans; i++ ) {
            knots.setValue(i + 1, i);
        }
        return knots;
    }

    static RangedArray<int> getMultiplicities(int spans, int degree)
    {
        RangedArray<int> multiplicities(1, spans + 1);
        for ( int i = 0; i <= spans; i++ ) {
            multiplicities.setValue(i + 1, i == 0 || i == spans ? degree + 1 : degree);
        }
        return multiplicities;
    }
};

#endif
