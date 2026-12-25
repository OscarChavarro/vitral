#include <stdio.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/shapeDescriptor/PrimitiveCountShapeDescriptor.h"
PrimitiveCountShapeDescriptor::PrimitiveCountShapeDescriptor(const String* labelRef) :
    ShapeDescriptor(labelRef) {
    featureVector = new double[numberOfElements];
    for (int i = 0; i < numberOfElements; i++) {
        featureVector[i] = 0.0;
    }
}

PrimitiveCountShapeDescriptor::~PrimitiveCountShapeDescriptor() {
    if (featureVector != NULL) {
        delete[] featureVector;
        featureVector = NULL;
    }
}

void PrimitiveCountShapeDescriptor::setFeature(int primitiveType, long count) {
    if (primitiveType < 0 || primitiveType >= numberOfElements) {
        return;
    }
    featureVector[primitiveType] = (double)count;
}

double* PrimitiveCountShapeDescriptor::getFeatureVector() const {
    if (featureVector == NULL) {
        return NULL;
    }
    /// OWN: returned to the caller.
    double* copy = new double[numberOfElements];
    for (int i = 0; i < numberOfElements; i++) {
        copy[i] = featureVector[i];
    }
    return copy;
}

void PrimitiveCountShapeDescriptor::setFeatureVector(double* vectorRef) {
    if (vectorRef == NULL) {
        return;
    }
    for (int i = 0; i < numberOfElements; i++) {
        featureVector[i] = vectorRef[i];
    }
}

String* PrimitiveCountShapeDescriptor::toString() const {
    char fullBuffer[4096];
    int offset = 0;
    offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "Primitive counts for %d types:\n", numberOfElements);

    for (int i = 0; i < numberOfElements; i++) {
        String formatted = VSDK::formatDouble(featureVector[i]);
        offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "  - %s\n", formatted.c_str());
    }

    /// OWN: returned to the caller.
    String* result = new String(fullBuffer);
    return result;
}

const Class PrimitiveCountShapeDescriptor::CLASS = { "PrimitiveCountShapeDescriptor", &ShapeDescriptor::CLASS };

const Class *
PrimitiveCountShapeDescriptor::getClass() const
{
    return &CLASS;
}
