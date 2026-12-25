#include <math.h>
#include <stdio.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/shapeDescriptor/FourierShapeDescriptor.h"
FourierShapeDescriptor::FourierShapeDescriptor(const String* labelRef) :
    ShapeDescriptor(labelRef) {
    featureVector = new double[numberOfElements * numberOfHarmonics];
    for (int i = 0; i < numberOfElements * numberOfHarmonics; i++) {
        featureVector[i] = 0.0;
    }
}

FourierShapeDescriptor::~FourierShapeDescriptor() {
    if (featureVector != NULL) {
        delete[] featureVector;
        featureVector = NULL;
    }
}

void FourierShapeDescriptor::setFeature(int sphere, int harmonic, double r, double i) {
    if (sphere < 0 || sphere >= numberOfElements || harmonic < 0 || harmonic >= numberOfHarmonics) {
        return;
    }
    double harmonicAmplitude = sqrt(r * r + i * i);
    featureVector[sphere * numberOfHarmonics + harmonic] = harmonicAmplitude;
}

double* FourierShapeDescriptor::getFeatureVector() const {
    if (featureVector == NULL) {
        return NULL;
    }
    /// OWN: returned to the caller.
    double* copy = new double[numberOfElements * numberOfHarmonics];
    for (int i = 0; i < numberOfElements * numberOfHarmonics; i++) {
        copy[i] = featureVector[i];
    }
    return copy;
}

void FourierShapeDescriptor::setFeatureVector(double* vectorRef) {
    if (vectorRef == NULL) {
        return;
    }
    for (int i = 0; i < numberOfElements * numberOfHarmonics; i++) {
        featureVector[i] = vectorRef[i];
    }
}

String* FourierShapeDescriptor::toString() const {
    char fullBuffer[8192];
    int offset = 0;
    offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "SphericalHarmonics amplitudes for %d spheres and %d harmonics:\n",
        numberOfElements, numberOfHarmonics);

    for (int i = 0; i < numberOfElements * numberOfHarmonics; i++) {
        String formatted = VSDK::formatDouble(featureVector[i]);
        offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "  - %s\n", formatted.c_str());
    }

    /// OWN: returned to the caller.
    String* result = new String(fullBuffer);
    return result;
}

const Class FourierShapeDescriptor::CLASS = { "FourierShapeDescriptor", &ShapeDescriptor::CLASS };

const Class *
FourierShapeDescriptor::getClass() const
{
    return &CLASS;
}
