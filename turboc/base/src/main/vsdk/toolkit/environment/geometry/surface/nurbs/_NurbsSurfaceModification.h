#ifndef __NURBS_SURFACE_MODIFICATION__
#define __NURBS_SURFACE_MODIFICATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
 * Changes the data of a NURBS surface: other knots, other degree, another origin or a part of the surface, without changing the
 * shape of what remains; and moves poles so that the surface goes through a point.
 *
 * Each operation works in one of the two parameters, that `inUDirection` chooses. The functions that can leave the surface as it was
 * return false in that case.
 */
class _NurbsSurfaceModification {
public:
    /** Part of the domain of one parameter that remains after segment. */
    class Interval {
    private:
        double first;
        double last;
        double tolerance;
        BOOLEAN cut;

    public:
        /** @param cut if it is false, the interval is the whole domain, and the basis keeps its knots */
        Interval(double first, double last, double tolerance, BOOLEAN cut)
            : first(first), last(last), tolerance(tolerance), cut(cut)
        {}

        double getFirst() const { return first; }

        double getLast() const { return last; }

        double getTolerance() const { return tolerance; }

        BOOLEAN isCut() const { return cut; }
    };

    /** Throws InvalidBSplineException if the degree is lower than the one of the surface, or too high. */
    static BOOLEAN increaseDegree(_NurbsSurfaceData& surface, BOOLEAN inUDirection, int degree);

    /**
     * Inserts knots, or increases the multiplicity of the ones that the surface has within the tolerance.
     * @param addMultiplicities the multiplicities are added to the ones that the knots have; otherwise they are the final ones
     */
    static BOOLEAN insertKnots(_NurbsSurfaceData& surface, BOOLEAN inUDirection, const RangedArray<double>& newKnots,
        const RangedArray<int>& newMultiplicities, double tolerance, BOOLEAN addMultiplicities);

    /**
     * Reduces the multiplicity of a knot, and removes it if it is 0, when the surface moves less than the tolerance.
     * @param changed tells if the surface is another one
     * @return false if it was not possible
     */
    static BOOLEAN removeKnot(_NurbsSurfaceData& surface, BOOLEAN inUDirection, int knotIndex, int multiplicity,
        double tolerance, BOOLEAN& changed);

    static void reverse(_NurbsSurfaceData& surface, BOOLEAN inUDirection);

    /** Leaves only the part of the surface in two intervals; it is not periodic in the parameters that are cut. */
    static void segment(_NurbsSurfaceData& surface, const Interval& uInterval, const Interval& vInterval);

    static void setPeriodic(_NurbsSurfaceData& surface, BOOLEAN inUDirection);

    static BOOLEAN setNotPeriodic(_NurbsSurfaceData& surface, BOOLEAN inUDirection);

    /** Makes a periodic surface start at another one of its knots. */
    static void setOrigin(_NurbsSurfaceData& surface, BOOLEAN inUDirection, int knotIndex);

    /**
     * Moves the point at (u, v) by a displacement, changing only the poles of a rectangle of the grid. The indices of the poles
     * that change are 0 if it was not possible.
     */
    static BOOLEAN movePoint(_NurbsSurfaceData& surface, double uParameter, double vParameter,
        const Vector3Dd& displacement, int uFirstPole, int uLastPole, int vFirstPole, int vLastPole,
        int& uFirstModifiedPole, int& uLastModifiedPole, int& vFirstModifiedPole, int& vLastModifiedPole);
};

#endif
