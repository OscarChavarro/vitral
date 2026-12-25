#ifndef __SHAPE_DESCRIPTOR__
#define __SHAPE_DESCRIPTOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ShapeDescriptor : public MediaEntity {

protected:
    /// OWN: deleted in `ShapeDescriptor::setLabel`, `ShapeDescriptor::~ShapeDescriptor`.
    java::String* label;

public:
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    ShapeDescriptor(const java::String* labelRef);
    ShapeDescriptor(const ShapeDescriptor &) = delete;
    ShapeDescriptor &operator=(const ShapeDescriptor &) = delete;
    virtual ~ShapeDescriptor();

    /// OWN (return): new object; the caller deletes it.
    java::String* getLabel() const;
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    void setLabel(const java::String* labelRef);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const {
        return nullptr;
    }

    /// @return the number of elements of `getFeatureVector` (in Java, its length)
    virtual int getFeatureVectorSize() const {
        return 0;
    }

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef) {
    }
};

#endif
