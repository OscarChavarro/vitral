#ifndef __VULKAN_BEZIER_NET__
#define __VULKAN_BEZIER_NET__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Control net of a bicubic Bezier patch, that the packers of the patches cut as
the CPU does: point (i, j) has parameters u = i/3 and v = j/3.
*/
class VulkanBezierNet {
  private:
    Vector3Dd points[4][4];

  public:
    const Vector3Dd &getPoint(int i, int j) const;
    void setPoint(int i, int j, const Vector3Dd &value);

    /** Halves in u, by the algorithm of de Casteljau */
    void splitU(VulkanBezierNet &low, VulkanBezierNet &high) const;
    /** Halves in v */
    void splitV(VulkanBezierNet &low, VulkanBezierNet &high) const;
};

#endif
