#ifndef __PRIMITIVE_COUNT_SHAPE_DESCRIPTOR__
#define __PRIMITIVE_COUNT_SHAPE_DESCRIPTOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
/**
Stores primitive counts as a feature vector. Based on the primitive types
defined in the VSDK utility class.
*/
class PrimitiveCountShapeDescriptor : public ShapeDescriptor {

private:
    /// OWN: deleted in `PrimitiveCountShapeDescriptor::~PrimitiveCountShapeDescriptor`.
    double* featureVector;
    static const int numberOfElements = 16;

public:
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    PrimitiveCountShapeDescriptor(const java::String* labelRef);
    PrimitiveCountShapeDescriptor(const PrimitiveCountShapeDescriptor &) = delete;
    PrimitiveCountShapeDescriptor &operator=(const PrimitiveCountShapeDescriptor &) = delete;
    virtual ~PrimitiveCountShapeDescriptor();

    void setFeature(int primitiveType, long count);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const override;

    virtual int getFeatureVectorSize() const override {
        return numberOfElements;
    }

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef) override;

    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;
};

#endif
