#ifndef __VULKAN_POLYNOMIAL_SURFACE_PACKER__
#define __VULKAN_POLYNOMIAL_SURFACE_PACKER__

#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

class PolynomialSurface;

/**
`PolynomialSurface` for `polynomialSurface.glsl`, from its natural center and
with coefficients up to 1: both keep the digits of a single precision solver.
*/
class VulkanPolynomialSurfacePacker : public VulkanGeometryPacker {
  private:
    static const int VARIABLES = 3;

    static void findCenter(int order, const double *coefficients, double *outCenter);
    static void translate(int order, const double *source, const double *center, double *outTarget);
    static double sumOfMagnitudes(int count, const double *coefficients);
    static double normalize(
        const PolynomialSurface &surface, double *outCenter, double *outCoefficients);

  public:
    /** The factor of the packed coefficients: the shaders find the value of
    the surface multiplied by it */
    static double getScale(const PolynomialSurface &surface);
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
