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
    static const int numberOfElements = 32;
    static const int numberOfHarmonics = 16;

public:
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    FourierShapeDescriptor(const java::String* labelRef);
    FourierShapeDescriptor(const FourierShapeDescriptor &) = delete;
    FourierShapeDescriptor &operator=(const FourierShapeDescriptor &) = delete;
    virtual ~FourierShapeDescriptor();

    /**
    Set the Fourier transform (spherical harmonic) for sphere `sphere`, harmonic `harmonic` to complex value <r, i>
    */
    void setFeature(int sphere, int harmonic, double r, double i);

    /// OWN (return): new array, or null when there is none; the caller releases it with `delete[]`.
    virtual double* getFeatureVector() const override;

    virtual int getFeatureVectorSize() const override {
        return numberOfElements * numberOfHarmonics;
    }

    /// BORROW: `vectorRef`: valid during the call; never deleted here.
    virtual void setFeatureVector(double* vectorRef) override;

    /// OWN (return): new object; the caller deletes it.
    java::String* toString() const;
};

#endif
