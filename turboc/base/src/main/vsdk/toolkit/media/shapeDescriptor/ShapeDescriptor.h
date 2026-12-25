#ifndef __SHAPE_DESCRIPTOR__
#define __SHAPE_DESCRIPTOR__

#include <stddef.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ShapeDescriptor : public MediaEntity {

protected:
    /// OWN: deleted in `ShapeDescriptor::setLabel`, `ShapeDescriptor::~ShapeDescriptor`.
    String* label;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `labelRef`: valid during the call; never deleted here.
    ShapeDescriptor(const String* labelRef);
    virtual ~ShapeDescriptor();

    /// OWN (return): new object; the caller deletes it.
    String* getLabel() const;
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    void setLabel(const String* labelRef);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const {
        return NULL;
    }

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef) {
    }
private:
    // Not copyable: declared and not defined
    ShapeDescriptor(const ShapeDescriptor&);
    ShapeDescriptor& operator=(const ShapeDescriptor&);
};

#endif
