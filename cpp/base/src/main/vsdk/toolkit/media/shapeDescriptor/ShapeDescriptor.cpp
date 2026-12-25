#include "java/lang/String.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
ShapeDescriptor::ShapeDescriptor(const java::String* labelRef) {
    if (labelRef != nullptr) {
        label = new java::String(*labelRef);
    } else {
        label = nullptr;
    }
}

ShapeDescriptor::~ShapeDescriptor() {
    if (label != nullptr) {
        delete label;
        label = nullptr;
    }
}

java::String* ShapeDescriptor::getLabel() const {
    if (label != nullptr) {
        return new java::String(*label);
    }
    return nullptr;
}

void ShapeDescriptor::setLabel(const java::String* labelRef) {
    if (label != nullptr) {
        delete label;
    }
    if (labelRef != nullptr) {
        label = new java::String(*labelRef);
    } else {
        label = nullptr;
    }
}
