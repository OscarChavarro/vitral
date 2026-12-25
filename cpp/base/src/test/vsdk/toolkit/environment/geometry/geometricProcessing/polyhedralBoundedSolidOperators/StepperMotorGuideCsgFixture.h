#ifndef __STEPPER_MOTOR_GUIDE_CSG_FIXTURE__
#define __STEPPER_MOTOR_GUIDE_CSG_FIXTURE__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"

/**
Self-contained CSG fixture derived from
`TangibleInterfaceCubeFixture::STEPER_MOTOR_GUIDE`.
C++ counterpart of Java's `StepperMotorGuideCsgFixture` (test code).
*/
class StepperMotorGuideCsgFixture
{
public:
    static constexpr double MILLIMETERS_TO_MODEL_UNITS = 0.01;
    static constexpr double mm(double value)
    {
        return value * MILLIMETERS_TO_MODEL_UNITS;
    }

    static double baseTopZ();
    static double transitionZ();
    static double centerX();
    static double centerY();

    static SolidPtr createLegacyLowerCoupler();
    static SolidPtr createLegacyBearingSleeve();
    static SolidPtr createCorrectedSteppedTube();
    static SolidPtr createCorrectedFinalGuide();
    static bool containsMaterialAt(const SolidPtr& solid, double x, double y,
        double z);
    static bool hasLoopWithFewerThanThreeDistinctEdges(const SolidPtr& solid);

private:
    StepperMotorGuideCsgFixture();
};

#endif
