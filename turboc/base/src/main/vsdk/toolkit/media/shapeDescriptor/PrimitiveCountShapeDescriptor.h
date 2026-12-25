#ifndef __PRMTV_CNT_SHP_DSCRPTR__
#define __PRMTV_CNT_SHP_DSCRPTR__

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
    enum { numberOfElements = 16 };

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `labelRef`: valid during the call; never deleted here.
    PrimitiveCountShapeDescriptor(const String* labelRef);
    virtual ~PrimitiveCountShapeDescriptor();

    void setFeature(int primitiveType, long count);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const;

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef);

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
private:
    // Not copyable: declared and not defined
    PrimitiveCountShapeDescriptor(const PrimitiveCountShapeDescriptor&);
    PrimitiveCountShapeDescriptor& operator=(const PrimitiveCountShapeDescriptor&);
};

#endif
