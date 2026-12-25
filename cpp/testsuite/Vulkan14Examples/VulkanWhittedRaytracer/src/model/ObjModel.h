#ifndef __OBJ_MODEL__
#define __OBJ_MODEL__

#include <stdint.h>

#include "java/util/ArrayList.h"
#include "model/WaveFrontMaterial.h"

class ObjModel {
  public:
    ObjModel() = default;
    ObjModel(const ObjModel &src)
    {
        nbIndices = src.nbIndices;
        nbVertices = src.nbVertices;
        copyArrayList(src.materialsHost, materialsHost);
    }
    ObjModel &
    operator=(const ObjModel &src)
    {
        if (this == &src) {
            return *this;
        }
        nbIndices = src.nbIndices;
        nbVertices = src.nbVertices;
        copyArrayList(src.materialsHost, materialsHost);
        return *this;
    }

    uint32_t nbIndices{0};
    uint32_t nbVertices{0};
    java::ArrayList<WaveFrontMaterial> materialsHost;

  private:
    template <class T>
    static void
    copyArrayList(const java::ArrayList<T> &src, java::ArrayList<T> &dst)
    {
        dst.clear();
        for (long int i = 0; i < src.size(); i++) {
            dst.add(src.get(i));
        }
    }
};

#endif
