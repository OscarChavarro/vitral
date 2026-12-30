#ifndef __RAYMARCHING_CONFIGURATION__
#define __RAYMARCHING_CONFIGURATION__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingMethod.h"

/**
Parameters of the marching of a ray
*/
class RaymarchingConfiguration {
  private:
    RaymarchingMethod method;
    double stepSize;
    int maximumSteps;
    double maximumDistance;
    double clarityProportion;
    double clarityExponent;
    int pruningLevels;
    int regionLevels;
    double precision;
    bool convexity;
    double relaxation;
    double planarRelaxation;
    double amplification;
    Vector3Dd eye;
    bool eyeKnown;

  public:
    static const int DEFAULT_MAXIMUM_STEPS = 10000;
    static constexpr double DEFAULT_MAXIMUM_DISTANCE = 1e6;
    static const int DEFAULT_PRUNING_LEVELS = 4;
    static constexpr double DEFAULT_PRECISION = 1e-7;
    /** "In our test scenes" the best one, [KEIN2014] section 4 */
    static constexpr double DEFAULT_RELAXATION = 1.2;
    /** With 1, the rounding errors would undo half of the steps towards a plane */
    static constexpr double DEFAULT_PLANAR_RELAXATION = 0.9;
    /** [GALI2020], section 3.2 and figure 4 */
    static constexpr double DEFAULT_AMPLIFICATION = 2;

    RaymarchingConfiguration()
        : method(RaymarchingMethod::UNBOUNDING_SPHERES), stepSize(0), maximumSteps(DEFAULT_MAXIMUM_STEPS),
          maximumDistance(DEFAULT_MAXIMUM_DISTANCE), clarityProportion(0), clarityExponent(1),
          pruningLevels(DEFAULT_PRUNING_LEVELS), regionLevels(0), precision(DEFAULT_PRECISION), convexity(true),
          relaxation(DEFAULT_RELAXATION), planarRelaxation(DEFAULT_PLANAR_RELAXATION),
          amplification(DEFAULT_AMPLIFICATION), eye(0, 0, 0), eyeKnown(false) {}

    RaymarchingMethod getMethod() const { return method; }
    void setMethod(RaymarchingMethod newMethod) { method = newMethod; }

    /** @return the step of `FIXED_STEP` in world units, or 0 if the size of the bodies decides it */
    double getStepSize() const { return stepSize; }
    void setStepSize(double newStepSize) { stepSize = newStepSize; }

    /** @return the steps after which a ray abandons a body */
    int getMaximumSteps() const { return maximumSteps; }
    void setMaximumSteps(int newMaximumSteps) { maximumSteps = newMaximumSteps; }

    /** @return the distance where a ray ends, for the bodies without a box */
    double getMaximumDistance() const { return maximumDistance; }
    void setMaximumDistance(double newMaximumDistance) { maximumDistance = newMaximumDistance; }

    /**
    The clarity function of [HART1989b], section 4.2: at a distance d from the
    eye, `UNBOUNDING_SPHERES` and `ENHANCED_SPHERE_TRACING` take as surface
    what is closer than proportion * d ^ exponent, which is also their
    smallest step.
    @return the proportion, or 0 if the size of the pixels decides it
    */
    double getClarityProportion() const { return clarityProportion; }
    void setClarityProportion(double newProportion) { clarityProportion = newProportion; }

    /** @return 0 for a constant tolerance, 1 for one that follows the size of the pixels in perspective */
    double getClarityExponent() const { return clarityExponent; }
    void setClarityExponent(double newExponent) { clarityExponent = newExponent; }

    /**
    @return initial subdivisions of the box of each body in the space pruning
    of the methods that isolate roots; they change the speed and not the result
    */
    int getPruningLevels() const { return pruningLevels; }
    void setPruningLevels(int newPruningLevels) { pruningLevels = newPruningLevels; }

    /**
    @return the levels of the grid that simplifies the constructive solids by
    regions, in all the methods (see `CsgRegionGrid`), or 0 without it
    */
    int getRegionLevels() const { return regionLevels; }
    void setRegionLevels(int newRegionLevels) { regionLevels = newRegionLevels; }

    /**
    The convergence test of [HART1996a], figure 1, relative to the distance to
    the eye, as the rounding errors are
    @return the distance to a surface that `SPHERE_TRACING` takes as a hit, at a distance of 1
    */
    double getPrecision() const { return precision; }
    void setPrecision(double newPrecision) { precision = newPrecision; }

    /**
    @return true if `SPHERE_TRACING` and `ENHANCED_SPHERE_TRACING` make longer steps towards convex solids, and
    the last one looks for the exit of a convex solid from outside
    */
    bool usesConvexity() const { return convexity; }
    void setConvexityUsed(bool used) { convexity = used; }

    /**
    @return the step of `ENHANCED_SPHERE_TRACING` divided by the distance, in [1, 2) ([KEIN2014], section 3.1);
    with 1 there is no relaxation
    */
    double getRelaxation() const { return relaxation; }
    void setRelaxation(double newRelaxation) { relaxation = newRelaxation; }

    /**
    @return the part of the next distance, inferred by `PLANAR_SPHERE_TRACING`, that it adds to a step, in [0, 1]
    ([BALI2018], algorithm 3); with 0 the steps are those of `SPHERE_TRACING`
    */
    double getPlanarRelaxation() const { return planarRelaxation; }
    void setPlanarRelaxation(double newRelaxation) { planarRelaxation = newRelaxation; }

    /**
    @return the length of the segment that `SEGMENT_TRACING` examines, divided by the last step, larger than 1
    (the factor kappa of [GALI2020], section 3.2)
    */
    double getAmplification() const { return amplification; }
    void setAmplification(double newAmplification) { amplification = newAmplification; }

    /**
    Sets the origin of the rays of the camera: the tolerances and the error of
    a hit grow with the distance to the eye. `SimpleRaymarcher::forCamera`
    does it.
    */
    void setEye(const Vector3Dd& newEye)
    {
        eye = newEye;
        eyeKnown = true;
    }
    /**
    @return the distance from the eye to a position, or 0 without an eye. The
    path of a ray that was reflected or refracted is longer: then the
    tolerance is smaller than it could be
    */
    double distanceFromEye(const Vector3Dd& position) const
    {
        return eyeKnown ? position.subtract(eye).length() : 0;
    }
};

#endif
