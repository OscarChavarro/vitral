#include "java/lang/Double.h"
#include <cmath>
#include <cstdio>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/shapeDescriptor/GeometryMetadata.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
long GeometryMetadata::lastId = 0;

GeometryMetadata::GeometryMetadata() : filename(nullptr) {
    lastId++;
    id = lastId;
}

GeometryMetadata::~GeometryMetadata() {
    for (long int i = 0; i < descriptors.size(); i++) {
        if (descriptors.get(i) != nullptr) {
            delete descriptors.get(i);
            descriptors.get(i) = nullptr;
        }
    }
    descriptors.clear();

    if (filename != nullptr) {
        delete filename;
        filename = nullptr;
    }
}

double GeometryMetadata::doMinskowskiDistance(
    const GeometryMetadata* otherRef,
    double s,
    const java::String* subGroupRef) const {
    if (otherRef == nullptr || subGroupRef == nullptr) {
        return java::Double::MAX_VALUE;
    }

    /// BORROW: `aaRef`; valid in this function; never deleted here.
    ShapeDescriptor* aRef = nullptr;
    /// BORROW: `bbRef`; valid in this function; never deleted here.
    ShapeDescriptor* bRef = nullptr;

    for (long int i = 0; i < descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* aaRef = descriptors.get(i);
        if (aaRef != nullptr) {
            /// OWN: deleted in this function.
            java::String* label = aaRef->getLabel();
            if (label != nullptr && label->equals(*subGroupRef)) {
                aRef = aaRef;
            }
            delete label;
        }
    }
    if (aRef == nullptr) {
        return java::Double::MAX_VALUE;
    }

    for (long int i = 0; i < otherRef->descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* bbRef = otherRef->descriptors.get(i);
        if (bbRef != nullptr) {
            /// OWN: deleted in this function.
            java::String* label = bbRef->getLabel();
            if (label != nullptr && label->equals(*subGroupRef)) {
                bRef = bbRef;
            }
            delete label;
        }
    }
    if (bRef == nullptr) {
        return java::Double::MAX_VALUE;
    }

    /// OWN: deleted in this function.
    double* av = aRef->getFeatureVector();
    /// OWN: deleted in this function.
    double* bv = bRef->getFeatureVector();

    if (av == nullptr || bv == nullptr) {
        if (av != nullptr) delete[] av;
        if (bv != nullptr) delete[] bv;
        return java::Double::MAX_VALUE;
    }

    int avLength = aRef->getFeatureVectorSize();
    int bvLength = bRef->getFeatureVectorSize();

    if (avLength != bvLength) {
        delete[] av;
        delete[] bv;
        return java::Double::MAX_VALUE;
    }

    double acum = 0.0;
    for (int j = 0; j < avLength; j++) {
        acum += std::pow(std::abs(av[j] - bv[j]), s);
    }

    delete[] av;
    delete[] bv;

    return std::pow(acum, 1.0 / s);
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

void GeometryMetadata::setFilename(const java::String* filenameRef) {
    if (filenameRef != nullptr && filenameRef->length() > 0) {
        if (this->filename != nullptr) {
            delete this->filename;
        }
        this->filename = new java::String(*filenameRef);
    } else {
        if (this->filename != nullptr) {
            delete this->filename;
            this->filename = nullptr;
        }
    }
}

java::String* GeometryMetadata::getFilename() const {
    if (filename != nullptr) {
        return new java::String(*filename);
    }
    return nullptr;
}

java::ArrayList<ShapeDescriptor*>& GeometryMetadata::getDescriptors() {
    return descriptors;
}

const java::ArrayList<ShapeDescriptor*>& GeometryMetadata::getDescriptors() const {
    return descriptors;
}

ShapeDescriptor* GeometryMetadata::getDescriptorByName(const java::String* nameRef) const {
    if (nameRef == nullptr) {
        return nullptr;
    }

    for (long int i = 0; i < descriptors.size(); i++) {
        /// BORROW: element of `descriptors`; valid in this function; never deleted here.
        ShapeDescriptor* sRef = descriptors.get(i);
        if (sRef != nullptr) {
            /// OWN: deleted in this function.
            java::String* label = sRef->getLabel();
            if (label != nullptr && label->equals(*nameRef)) {
                delete label;
                return sRef;
            }
            delete label;
        }
    }
    return nullptr;
}

void GeometryMetadata::addDescriptor(ShapeDescriptor* descriptor) {
    if (descriptor != nullptr) {
        descriptors.add(descriptor);
    }
}

java::String* GeometryMetadata::toString() const {
    char fullBuffer[4096];
    int offset = 0;
    /// BORROW: result of `String::c_str`, string constant; valid in this function; never deleted
    /// here.
    const char* filename_strRef = filename != nullptr ? filename->c_str() : "nullptr";

    offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset,
        "%s\n    . %ld shape descriptors\n",
        filename_strRef, descriptors.size());

    for (long int i = 0; i < descriptors.size(); i++) {
        offset += snprintf(fullBuffer + offset, sizeof(fullBuffer) - offset, "        . descriptor_%ld\n", i);
    }

    /// OWN: returned to the caller.
    java::String* msg = new java::String(fullBuffer);
    return msg;
}
