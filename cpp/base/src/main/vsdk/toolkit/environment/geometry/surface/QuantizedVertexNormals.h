#ifndef __QUANTIZED_VERTEX_NORMALS__
#define __QUANTIZED_VERTEX_NORMALS__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
The directions that the normal of a vertex can have in the models `.mdl` and
`.md2`, whose files only have the index of the normal, in one byte. They are
spread over the sphere, and each one has a length of 1 but for its six decimals.

C++ port of Java's `vsdk.toolkit.environment.geometry.surface.QuantizedVertexNormals`.
C++ port note: the table has numbers, not vectors, so that it does not depend on
the order of the static constructors; `get` gives a vector by value.
*/
class QuantizedVertexNormals final {
  public:
    static constexpr int COUNT = 162;

  private:
    static const double NORMALS[COUNT][3];

    QuantizedVertexNormals();

  public:
    /** @param index from 0 to COUNT - 1 */
    static Vector3Dd get(int index);
};

#endif
