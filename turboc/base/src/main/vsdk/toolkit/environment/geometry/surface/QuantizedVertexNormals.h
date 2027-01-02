#ifndef __QUANTIZED_VERTEX_NORMALS__
#define __QUANTIZED_VERTEX_NORMALS__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
The directions that the normal of a vertex can have in the models `.mdl` and
`.md2`, whose files only have the index of the normal, in one byte. They are
spread over the sphere, and each one has a length of 1 but for its six decimals.

C++ port of Java's `vsdk.toolkit.environment.geometry.surface.QuantizedVertexNormals`.
*/
class QuantizedVertexNormals
{
  private:
    // No instances
    QuantizedVertexNormals();

  public:
    enum { COUNT = 162 };

    static Vector3Dd get(int index);
};

#endif
