#ifndef __FOURIER_SHAPE_DESCRIPTOR__
#define __FOURIER_SHAPE_DESCRIPTOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/shapeDescriptor/ShapeDescriptor.h"
/**
Stores the feature vector for a set of 32 elements
around a volume or image.
*/
class FourierShapeDescriptor : public ShapeDescriptor {

private:
    /// OWN: deleted in `FourierShapeDescriptor::~FourierShapeDescriptor`.
    double* featureVector;
    enum {
        numberOfElements = 32,
        numberOfHarmonics = 16
    };

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// BORROW: `labelRef`: valid during the call; never deleted here.
    FourierShapeDescriptor(const String* labelRef);
    virtual ~FourierShapeDescriptor();

    /**
    Set the Fourier transform (spherical harmonic) for sphere `sphere`, harmonic `harmonic` to complex value <r, i>
    */
    void setFeature(int sphere, int harmonic, double r, double i);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const;

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef);

    /// OWN (return): new object; the caller deletes it.
    String* toString() const;
private:
    // Not copyable: declared and not defined
    FourierShapeDescriptor(const FourierShapeDescriptor&);
    FourierShapeDescriptor& operator=(const FourierShapeDescriptor&);
};

#endif
