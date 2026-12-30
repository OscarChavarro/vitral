#ifndef __VULKAN_SUBDIVIDED_PATCH_PACKER__
#define __VULKAN_SUBDIVIDED_PATCH_PACKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPacker.h"

class SubdividedBezierPatch;
class VulkanBezierNet;

/**
`SubdividedBezierPatch` for `subdividedPatch.glsl`: the triangles of its
subdivision, in the order in which the class tests them.
*/
class VulkanSubdividedPatchPacker : public VulkanGeometryPacker {
  private:
    /** The triangles of a patch, in the layout of the module */
    class Triangles {
      private:
        java::ArrayList<double> positions;
        java::ArrayList<double> normals;
        java::ArrayList<double> data;

      public:
        /** A flat triangle, or nothing when it is degenerate */
        void add(const Vector3Dd &v1, const Vector3Dd &v2, const Vector3Dd &v3);
        void add(const Vector3Dd (&v)[3], const Vector3Dd (&n)[3], const Vector3Dd &plane);
        long int size() const;
        void write(bool isSmooth, VulkanGeometryTables &tables) const;
    };

    // An adaptive subdivision without a flatness that stops it has 4^steps
    // pieces: more triangles than these are not packed
    static const long int MAXIMUM_TRIANGLES = 1L << 20;

    static void addGrid(const SubdividedBezierPatch &patch, Triangles &triangles);
    static void addPieces(const SubdividedBezierPatch &patch, const VulkanBezierNet &net, int depth,
        Triangles &triangles);

  public:
    bool pack(const Geometry &geometry, VulkanGeometryTables &tables) const override;
};

#endif
