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
    double* featureVector;
    enum {
        numberOfElements = 32,
        numberOfHarmonics = 16
    };

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    FourierShapeDescriptor(const String* label);
    virtual ~FourierShapeDescriptor();

    /**
    Set the Fourier transform (spherical harmonic) for sphere `sphere`, harmonic `harmonic` to complex value <r, i>
    */
    void setFeature(int sphere, int harmonic, double r, double i);

    virtual double* getFeatureVector() const;

    virtual void setFeatureVector(double* vector);

    String* toString() const;
};

#endif
