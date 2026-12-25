#include <stddef.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
ShapeDescriptor::ShapeDescriptor(const String* labelRef) {
    if (labelRef != NULL) {
        label = new String(*labelRef);
    } else {
        label = NULL;
    }
}

ShapeDescriptor::~ShapeDescriptor() {
    if (label != NULL) {
        delete label;
        label = NULL;
    }
}

String* ShapeDescriptor::getLabel() const {
    if (label != NULL) {
        return new String(*label);
    }
    return NULL;
}

void ShapeDescriptor::setLabel(const String* labelRef) {
    if (label != NULL) {
        delete label;
    }
    if (labelRef != NULL) {
        label = new String(*labelRef);
    } else {
        label = NULL;
    }
}

const Class ShapeDescriptor::CLASS = { "ShapeDescriptor", &MediaEntity::CLASS };

const Class *
ShapeDescriptor::getClass() const
{
    return &CLASS;
}
