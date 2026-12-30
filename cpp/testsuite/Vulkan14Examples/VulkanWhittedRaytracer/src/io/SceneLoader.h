#ifndef __SCENE_LOADER__
#define __SCENE_LOADER__

#include "java/lang/String.h"

#include "model/ObjSceneData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "model/Scene.h"
#include "model/WaveFrontMaterial.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

class SceneLoader {
  public:
    void loadModel(Scene &scene, ObjSceneData &loaded, const java::String &filename,
        Matrix4x4f transform = Matrix4x4f(), uint32_t sbtRecordOffset = 0) const;

  private:
    static SimpleMaterial toLinearMaterial(const SimpleMaterial &m);
    static WaveFrontMaterial toWaveFrontMaterial(const SimpleMaterial &m);
    static WaveFrontMaterial defaultWaveFrontMaterial();
    static int32_t resolveTriangleMaterialIndex(
        int triIdx, java::ArrayList<java::ArrayList<int> > &materialRanges);
    static void loadWithVitral(const java::String &filename, ObjSceneData &out);
};

#endif
