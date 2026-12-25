#ifndef __VULKAN_BODY_INDEX__
#define __VULKAN_BODY_INDEX__

#include "java/util/ArrayList.h"

class VulkanGeometryTables;

/**
The header of a scene in integers[] and the hierarchy over its bodies, that
`sceneTraversal.glsl` documents: the bounded bodies are found with the
hierarchy, and the other ones are tested one by one.
*/
class VulkanBodyIndex {
  private:
    java::ArrayList<double> boxes;
    java::ArrayList<int> bounded;
    java::ArrayList<int> unbounded;

  public:
    static const int HEADER_SIZE = 4;

    /** @param box minimum and maximum corners (6) */
    void addBounded(int body, const double *box);
    void addUnbounded(int body);
    /**
    Writes the index of the bodies that were added.
    @param tables its integers begin with the `HEADER_SIZE` ones of the header
    @param numberOfBodies of the scene, with the ones out of the index
    */
    void write(VulkanGeometryTables &tables, int numberOfBodies) const;
};

#endif
