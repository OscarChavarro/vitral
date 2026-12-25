#include <cstdio>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/shapeDescriptor/PrimitiveCountShapeDescriptor.h"
PrimitiveCountShapeDescriptor::PrimitiveCountShapeDescriptor(const java::String* labelRef) :
    ShapeDescriptor(labelRef) {
    featureVector = new double[numberOfElements];
    for (int i = 0; i < numberOfElements; i++) {
        featureVector[i] = 0.0;
    }
}

PrimitiveCountShapeDescriptor::~PrimitiveCountShapeDescriptor() {
    if (featureVector != nullptr) {
        delete[] featureVector;
        featureVector = nullptr;
    }
}

void PrimitiveCountShapeDescriptor::setFeature(int primitiveType, long count) {
    if (primitiveType < 0 || primitiveType >= numberOfElements) {
        return;
    }
    featureVector[primitiveType] = (double)count;
}

double* PrimitiveCountShapeDescriptor::getFeatureVector() const {
    if (featureVector == nullptr) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    double* copy = new double[numberOfElements];
    for (int i = 0; i < numberOfElements; i++) {
        copy[i] = featureVector[i];
    }
    return copy;
}

void PrimitiveCountShapeDescriptor::setFeatureVector(double* vectorRef) {
    if (vectorRef == nullptr) {
        return;
    }
    for (int i = 0; i < numberOfElements; i++) {
        featureVector[i] = vectorRef[i];
    }
}

java::String* PrimitiveCountShapeDescriptor::toString() const {
    char fullBuffer[4096];
    int offset = 0;
    offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "Primitive counts for %d types:\n", numberOfElements);

    for (int i = 0; i < numberOfElements; i++) {
        java::String formatted = VSDK::formatDouble(featureVector[i]);
        offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "  - %s\n", formatted.c_str());
    }

    /// OWN: returned to the caller.
    java::String* result = new java::String(fullBuffer);
    return result;
}
