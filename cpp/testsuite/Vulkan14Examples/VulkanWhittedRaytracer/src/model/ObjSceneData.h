#ifndef __OBJ_SCENE_DATA__
#define __OBJ_SCENE_DATA__

#include "model/AppVertex.h"
#include "model/WaveFrontMaterial.h"
#include "java/util/ArrayList.h"

#include <cstdint>
#include "java/lang/String.h"

class ObjSceneData {
  public:
    java::ArrayList<AppVertex> vertices;
    java::ArrayList<uint32_t> indices;
    java::ArrayList<WaveFrontMaterial> materials;
    java::ArrayList<java::String> textures;
    java::ArrayList<int32_t> materialIndices;
};

#endif
