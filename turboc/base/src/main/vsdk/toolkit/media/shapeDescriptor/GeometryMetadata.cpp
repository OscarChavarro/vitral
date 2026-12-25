#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/shapeDescriptor/GeometryMetadata.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include <float.h>
long GeometryMetadata::lastId = 0;

GeometryMetadata::GeometryMetadata() : filename(NULL) {
    lastId++;
    id = lastId;
}

GeometryMetadata::~GeometryMetadata() {
    for (long int i = 0; i < descriptors.size(); i++) {
        if (descriptors.get(i) != NULL) {
            delete descriptors.get(i);
            descriptors.get(i) = NULL;
        }
    }
    descriptors.clear();

    if (filename != NULL) {
        delete filename;
        filename = NULL;
    }
}

double GeometryMetadata::doMinskowskiDistance(
    const GeometryMetadata* otherRef,
    double s,
    const String* subGroupRef) const {
    if (otherRef == NULL || subGroupRef == NULL) {
        return DBL_MAX;
    }

    /// BORROW: `aaRef`; valid in this function; never deleted here.
    ShapeDescriptor* aRef = NULL;
    /// BORROW: `bbRef`; valid in this function; never deleted here.
    ShapeDescriptor* bRef = NULL;

    long i;
    for (i = 0; i < descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* aaRef = descriptors.get(i);
        if (aaRef != NULL) {
            /// OWN: deleted in this function.
            String* label = aaRef->getLabel();
            if (label != NULL && label->equals(*subGroupRef)) {
                aRef = aaRef;
            }
            delete label;
        }
    }
    if (aRef == NULL) {
        return DBL_MAX;
    }

    for (i = 0; i < otherRef->descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* bbRef = otherRef->descriptors.get(i);
        if (bbRef != NULL) {
            /// OWN: deleted in this function.
            String* label = bbRef->getLabel();
            if (label != NULL && label->equals(*subGroupRef)) {
                bRef = bbRef;
            }
            delete label;
        }
    }
    if (bRef == NULL) {
        return DBL_MAX;
    }

    /// OWN: deleted in this function.
    double* av = aRef->getFeatureVector();
    /// OWN: deleted in this function.
    double* bv = bRef->getFeatureVector();

    if (av == NULL || bv == NULL) {
        if (av != NULL) delete[] av;
        if (bv != NULL) delete[] bv;
        return DBL_MAX;
    }

    int avLength = 0;
    int bvLength = 0;

    for (i = 0; i < 1024; i++) {
        if (av[i] == 0 && i > 0) {
            avLength = i;
            break;
        }
    }

    for (i = 0; i < 1024; i++) {
        if (bv[i] == 0 && i > 0) {
            bvLength = i;
            break;
        }
    }

    if (avLength != bvLength) {
        delete[] av;
        delete[] bv;
        return DBL_MAX;
    }

    double acum = 0.0;
    for (int j = 0; j < avLength; j++) {
        acum += pow(Cpp98Support::abs(av[j] - bv[j]), s);
    }

    delete[] av;
    delete[] bv;

    return pow(acum, 1.0 / s);
}

void GeometryMetadata::setId(long id_) {
    id = id_;
    if (lastId < id_) {
        lastId = id_;
    }
}

long GeometryMetadata::getId() const {
    return id;
}

void GeometryMetadata::setFilename(const String* filenameRef) {
    if (filenameRef != NULL && filenameRef->length() > 0) {
        if (this->filename != NULL) {
            delete this->filename;
        }
        this->filename = new String(*filenameRef);
    } else {
        if (this->filename != NULL) {
            delete this->filename;
            this->filename = NULL;
        }
    }
}

String* GeometryMetadata::getFilename() const {
    if (filename != NULL) {
        return new String(*filename);
    }
    return NULL;
}

ArrayList<ShapeDescriptor*>& GeometryMetadata::getDescriptors() {
    return descriptors;
}

const ArrayList<ShapeDescriptor*>& GeometryMetadata::getDescriptors() const {
    return descriptors;
}

ShapeDescriptor* GeometryMetadata::getDescriptorByName(const String* nameRef) const {
    if (nameRef == NULL) {
        return NULL;
    }

    for (long int i = 0; i < descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* sRef = descriptors.get(i);
        if (sRef != NULL) {
            /// OWN: deleted in this function.
            String* label = sRef->getLabel();
            if (label != NULL && label->equals(*nameRef)) {
                delete label;
                return sRef;
            }
            delete label;
        }
    }
    return NULL;
}

void GeometryMetadata::addDescriptor(ShapeDescriptor* descriptor) {
    if (descriptor != NULL) {
        descriptors.add(descriptor);
    }
}

String* GeometryMetadata::toString() const {
    char fullBuffer[4096];
    int offset = 0;
    /// BORROW: result of `String::c_str`, string constant; valid in this function; never deleted
    /// here.
    const char* filename_strRef = filename != NULL ? filename->c_str() : "NULL";

    offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset,
        "%s\n    . %ld shape descriptors\n",
        filename_strRef, (long)descriptors.size());

    for (long int i = 0; i < descriptors.size(); i++) {
        offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "        . descriptor_%ld\n", i);
    }

    /// OWN: returned to the caller.
    String* msg = new String(fullBuffer);
    return msg;
}

const Class GeometryMetadata::CLASS = { "GeometryMetadata", &MediaEntity::CLASS };

const Class *
GeometryMetadata::getClass() const
{
    return &CLASS;
}
