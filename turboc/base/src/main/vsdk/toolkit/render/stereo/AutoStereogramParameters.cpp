#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/stereo/AutoStereogramParameters.h"

const double AutoStereogramParameters::DEFAULT_OBSERVATION_DISTANCE = 14.0;
const double AutoStereogramParameters::DEFAULT_EYE_SEPARATION_DISTANCE = 2.3228;
const double AutoStereogramParameters::DEFAULT_MAX_DISTANCE = 12;
const double AutoStereogramParameters::DEFAULT_MIN_DISTANCE = 6;

// C++ port note: C++98 has no delegating constructors
AutoStereogramParameters::AutoStereogramParameters() :
    observationDistance(DEFAULT_OBSERVATION_DISTANCE),
    eyeSeparationDistance(DEFAULT_EYE_SEPARATION_DISTANCE),
    maxDistance(DEFAULT_MAX_DISTANCE),
    minDistance(DEFAULT_MIN_DISTANCE),
    horizontalPPI(DEFAULT_HORIZONTAL_PPI),
    verticalPPI(DEFAULT_VERTICAL_PPI)
{
}

AutoStereogramParameters::AutoStereogramParameters(
    double observationDistance, double eyeSeparationDistance,
    double maxDistance, double minDistance, int horizontalPPI,
    int verticalPPI) :
    observationDistance(observationDistance),
    eyeSeparationDistance(eyeSeparationDistance),
    maxDistance(maxDistance),
    minDistance(minDistance),
    horizontalPPI(horizontalPPI),
    verticalPPI(verticalPPI)
{
}

double AutoStereogramParameters::getObservationDistance() const
{
    return observationDistance;
}

void AutoStereogramParameters::setObservationDistance(
    double observationDistance)
{
    this->observationDistance = observationDistance;
}

double AutoStereogramParameters::getEyeSeparationDistance() const
{
    return eyeSeparationDistance;
}

void AutoStereogramParameters::setEyeSeparationDistance(
    double eyeSeparationDistance)
{
    this->eyeSeparationDistance = eyeSeparationDistance;
}

double AutoStereogramParameters::getMaxDistance() const
{
    return maxDistance;
}

void AutoStereogramParameters::setMaxDistance(double maxDistance)
{
    this->maxDistance = maxDistance;
}

double AutoStereogramParameters::getMinDistance() const
{
    return minDistance;
}

void AutoStereogramParameters::setMinDistance(double minDistance)
{
    this->minDistance = minDistance;
}

int AutoStereogramParameters::getHorizontalPPI() const
{
    return horizontalPPI;
}

void AutoStereogramParameters::setHorizontalPPI(int horizontalPPI)
{
    this->horizontalPPI = horizontalPPI;
}

int AutoStereogramParameters::getVerticalPPI() const
{
    return verticalPPI;
}

void AutoStereogramParameters::setVerticalPPI(int verticalPPI)
{
    this->verticalPPI = verticalPPI;
}
